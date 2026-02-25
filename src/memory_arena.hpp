#pragma once

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <new>
#include <unordered_map>
#include <vector>


namespace zpp {

// ─── Float Zone Memory Arena ────────────────────────────────────────────────
//
// A game-loop-aware memory allocator that:
// 1. Uses arena allocation for fast, GC-pause-free memory
// 2. Tracks entity lifetimes tied to world ticks
// 3. Supports "zones" that can be bulk-freed when entities leave scope
// 4. Avoids fragmentation through block-based allocation
//
// ─────────────────────────────────────────────────────────────────────────────

class FloatZoneArena {
public:
  static constexpr size_t DEFAULT_BLOCK_SIZE = 64 * 1024; // 64KB blocks
  static constexpr size_t DEFAULT_ALIGNMENT = 16;

  explicit FloatZoneArena(size_t block_size = DEFAULT_BLOCK_SIZE);
  ~FloatZoneArena();

  // Prevent copies
  FloatZoneArena(const FloatZoneArena &) = delete;
  FloatZoneArena &operator=(const FloatZoneArena &) = delete;

  // Move is fine
  FloatZoneArena(FloatZoneArena &&other) noexcept;
  FloatZoneArena &operator=(FloatZoneArena &&other) noexcept;

  // ── Core allocation ──
  void *allocate(size_t size, size_t alignment = DEFAULT_ALIGNMENT);

  template <typename T, typename... Args> T *create(Args &&...args) {
    void *mem = allocate(sizeof(T), alignof(T));
    return new (mem) T(std::forward<Args>(args)...);
  }

  // ── Entity lifetime management ──
  // Associate an allocation with an entity ID for lifetime tracking
  void *allocate_for_entity(uint64_t entity_id, size_t size,
                            size_t alignment = DEFAULT_ALIGNMENT);

  template <typename T, typename... Args>
  T *create_for_entity(uint64_t entity_id, Args &&...args) {
    void *mem = allocate_for_entity(entity_id, sizeof(T), alignof(T));
    return new (mem) T(std::forward<Args>(args)...);
  }

  // Release all memory associated with an entity
  void release_entity(uint64_t entity_id);

  // ── Tick-based lifetime ──
  // Mark allocations with a TTL in ticks
  void *allocate_with_ttl(size_t size, uint64_t ttl_ticks,
                          size_t alignment = DEFAULT_ALIGNMENT);

  // Called each tick — decrements TTL counters and frees expired allocations
  void tick(uint64_t current_tick);

  // ── Zone-based allocation ──
  struct ZoneMarker {
    size_t block_index;
    size_t offset;
  };

  // Push a new zone — all allocations after this can be bulk-freed
  ZoneMarker push_zone();

  // Pop back to a zone marker, freeing everything allocated since
  void pop_zone(ZoneMarker marker);

  // ── Stats ──
  size_t total_allocated() const;
  size_t total_capacity() const;
  size_t block_count() const;
  size_t entity_count() const;
  size_t ttl_allocation_count() const;

  // ── Reset ──
  void reset();

private:
  struct Block {
    uint8_t *data;
    size_t capacity;
    size_t used;

    Block(size_t cap);
    ~Block();
    Block(Block &&other) noexcept;
    Block &operator=(Block &&other) noexcept;
    Block(const Block &) = delete;
    Block &operator=(const Block &) = delete;

    void *try_allocate(size_t size, size_t alignment);
  };

  struct EntityAllocation {
    size_t block_index;
    size_t offset;
    size_t size;
  };

  struct TTLAllocation {
    size_t block_index;
    size_t offset;
    size_t size;
    uint64_t expire_tick;
  };

  size_t block_size_;
  std::vector<Block> blocks_;
  uint64_t current_tick_;

  // Entity lifetime tracking
  std::unordered_map<uint64_t, std::vector<EntityAllocation>>
      entity_allocations_;

  // TTL-based allocations
  std::vector<TTLAllocation> ttl_allocations_;

  void ensure_capacity(size_t size);
  Block &current_block();
};

// ─── Scoped Zone ────────────────────────────────────────────────────────────
// RAII wrapper for zone push/pop

class ScopedZone {
public:
  ScopedZone(FloatZoneArena &arena)
      : arena_(arena), marker_(arena.push_zone()) {}
  ~ScopedZone() { arena_.pop_zone(marker_); }

  ScopedZone(const ScopedZone &) = delete;
  ScopedZone &operator=(const ScopedZone &) = delete;

private:
  FloatZoneArena &arena_;
  FloatZoneArena::ZoneMarker marker_;
};

// ─── Frame Allocator ────────────────────────────────────────────────────────
// Resets every frame — for per-tick temporary allocations

class FrameAllocator {
public:
  explicit FrameAllocator(size_t capacity = 256 * 1024); // 256KB default
  ~FrameAllocator();

  FrameAllocator(const FrameAllocator &) = delete;
  FrameAllocator &operator=(const FrameAllocator &) = delete;

  void *allocate(size_t size,
                 size_t alignment = FloatZoneArena::DEFAULT_ALIGNMENT);

  template <typename T, typename... Args> T *create(Args &&...args) {
    void *mem = allocate(sizeof(T), alignof(T));
    return new (mem) T(std::forward<Args>(args)...);
  }

  void reset(); // Called once per frame/tick

  size_t used() const { return used_; }
  size_t capacity() const { return capacity_; }

private:
  uint8_t *data_;
  size_t capacity_;
  size_t used_;
};

} // namespace zpp
