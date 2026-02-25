#include "memory_arena.hpp"
#include <cstring>
#include <stdexcept>

namespace zpp {

// ─── Block ──────────────────────────────────────────────────────────────────

FloatZoneArena::Block::Block(size_t cap)
    : capacity(cap), used(0)
{
    data = static_cast<uint8_t*>(::operator new(cap, std::align_val_t{FloatZoneArena::DEFAULT_ALIGNMENT}));
}

FloatZoneArena::Block::~Block() {
    if (data) {
        ::operator delete(data, std::align_val_t{FloatZoneArena::DEFAULT_ALIGNMENT});
    }
}

FloatZoneArena::Block::Block(Block&& other) noexcept
    : data(other.data), capacity(other.capacity), used(other.used)
{
    other.data = nullptr;
    other.capacity = 0;
    other.used = 0;
}

FloatZoneArena::Block& FloatZoneArena::Block::operator=(Block&& other) noexcept {
    if (this != &other) {
        if (data) {
            ::operator delete(data, std::align_val_t{FloatZoneArena::DEFAULT_ALIGNMENT});
        }
        data = other.data;
        capacity = other.capacity;
        used = other.used;
        other.data = nullptr;
        other.capacity = 0;
        other.used = 0;
    }
    return *this;
}

void* FloatZoneArena::Block::try_allocate(size_t size, size_t alignment) {
    // Align the current offset
    size_t aligned_offset = (used + alignment - 1) & ~(alignment - 1);
    if (aligned_offset + size > capacity) return nullptr;

    void* ptr = data + aligned_offset;
    used = aligned_offset + size;
    return ptr;
}

// ─── FloatZoneArena ─────────────────────────────────────────────────────────

FloatZoneArena::FloatZoneArena(size_t block_size)
    : block_size_(block_size), current_tick_(0)
{
    blocks_.emplace_back(block_size_);
}

FloatZoneArena::~FloatZoneArena() = default;

FloatZoneArena::FloatZoneArena(FloatZoneArena&& other) noexcept
    : block_size_(other.block_size_),
      blocks_(std::move(other.blocks_)),
      current_tick_(other.current_tick_),
      entity_allocations_(std::move(other.entity_allocations_)),
      ttl_allocations_(std::move(other.ttl_allocations_))
{}

FloatZoneArena& FloatZoneArena::operator=(FloatZoneArena&& other) noexcept {
    if (this != &other) {
        block_size_ = other.block_size_;
        blocks_ = std::move(other.blocks_);
        current_tick_ = other.current_tick_;
        entity_allocations_ = std::move(other.entity_allocations_);
        ttl_allocations_ = std::move(other.ttl_allocations_);
    }
    return *this;
}

void FloatZoneArena::ensure_capacity(size_t size) {
    size_t needed = std::max(block_size_, size + FloatZoneArena::DEFAULT_ALIGNMENT);
    blocks_.emplace_back(needed);
}

FloatZoneArena::Block& FloatZoneArena::current_block() {
    return blocks_.back();
}

void* FloatZoneArena::allocate(size_t size, size_t alignment) {
    // Try current block first
    void* ptr = current_block().try_allocate(size, alignment);
    if (ptr) return ptr;

    // Need a new block
    ensure_capacity(size);
    ptr = current_block().try_allocate(size, alignment);
    assert(ptr != nullptr);
    return ptr;
}

void* FloatZoneArena::allocate_for_entity(uint64_t entity_id, size_t size, size_t alignment) {
    size_t block_idx = blocks_.size() - 1;
    void* ptr = allocate(size, alignment);

    // After allocate, the block index might have changed
    block_idx = blocks_.size() - 1;
    size_t offset = blocks_[block_idx].used - size;

    entity_allocations_[entity_id].push_back({block_idx, offset, size});
    return ptr;
}

void FloatZoneArena::release_entity(uint64_t entity_id) {
    // In an arena allocator, we can't truly free individual allocations.
    // But we track them so we can zero out the memory (prevent dangling reads)
    // and remove the entity from our tracking map.
    auto it = entity_allocations_.find(entity_id);
    if (it != entity_allocations_.end()) {
        for (auto& alloc : it->second) {
            if (alloc.block_index < blocks_.size()) {
                std::memset(blocks_[alloc.block_index].data + alloc.offset, 0, alloc.size);
            }
        }
        entity_allocations_.erase(it);
    }
}

void* FloatZoneArena::allocate_with_ttl(size_t size, uint64_t ttl_ticks, size_t alignment) {
    size_t block_idx = blocks_.size() - 1;
    void* ptr = allocate(size, alignment);
    block_idx = blocks_.size() - 1;
    size_t offset = blocks_[block_idx].used - size;

    ttl_allocations_.push_back({block_idx, offset, size, current_tick_ + ttl_ticks});
    return ptr;
}

void FloatZoneArena::tick(uint64_t current_tick) {
    current_tick_ = current_tick;

    // Expire TTL allocations
    auto it = std::remove_if(ttl_allocations_.begin(), ttl_allocations_.end(),
        [&](const TTLAllocation& alloc) {
            if (current_tick >= alloc.expire_tick) {
                if (alloc.block_index < blocks_.size()) {
                    std::memset(blocks_[alloc.block_index].data + alloc.offset, 0, alloc.size);
                }
                return true;
            }
            return false;
        });
    ttl_allocations_.erase(it, ttl_allocations_.end());
}

FloatZoneArena::ZoneMarker FloatZoneArena::push_zone() {
    return {blocks_.size() - 1, current_block().used};
}

void FloatZoneArena::pop_zone(ZoneMarker marker) {
    // Free all blocks after the marker block
    while (blocks_.size() > marker.block_index + 1) {
        blocks_.pop_back();
    }
    // Reset the marker block to the saved offset
    if (!blocks_.empty()) {
        blocks_[marker.block_index].used = marker.offset;
    }
}

size_t FloatZoneArena::total_allocated() const {
    size_t total = 0;
    for (auto& b : blocks_) total += b.used;
    return total;
}

size_t FloatZoneArena::total_capacity() const {
    size_t total = 0;
    for (auto& b : blocks_) total += b.capacity;
    return total;
}

size_t FloatZoneArena::block_count() const {
    return blocks_.size();
}

size_t FloatZoneArena::entity_count() const {
    return entity_allocations_.size();
}

size_t FloatZoneArena::ttl_allocation_count() const {
    return ttl_allocations_.size();
}

void FloatZoneArena::reset() {
    blocks_.clear();
    blocks_.emplace_back(block_size_);
    entity_allocations_.clear();
    ttl_allocations_.clear();
    current_tick_ = 0;
}

// ─── FrameAllocator ─────────────────────────────────────────────────────────

FrameAllocator::FrameAllocator(size_t capacity)
    : capacity_(capacity), used_(0)
{
    data_ = static_cast<uint8_t*>(::operator new(capacity_, std::align_val_t{FloatZoneArena::DEFAULT_ALIGNMENT}));
}

FrameAllocator::~FrameAllocator() {
    if (data_) {
        ::operator delete(data_, std::align_val_t{FloatZoneArena::DEFAULT_ALIGNMENT});
    }
}

void* FrameAllocator::allocate(size_t size, size_t alignment) {
    size_t aligned_offset = (used_ + alignment - 1) & ~(alignment - 1);
    if (aligned_offset + size > capacity_) {
        throw std::runtime_error("FrameAllocator out of memory");
    }
    void* ptr = data_ + aligned_offset;
    used_ = aligned_offset + size;
    return ptr;
}

void FrameAllocator::reset() {
    used_ = 0;
}

} // namespace zpp
