#include "event_system.hpp"
#include <algorithm>

namespace zpp {

// ─── EventBus ───────────────────────────────────────────────────────────────

EventBus::EventBus() : next_sub_id_(1), current_tick_(0) {}
EventBus::~EventBus() = default;

uint64_t EventBus::subscribe(const std::string& event_name, EventHandler handler,
                              uint64_t entity_id, bool once) {
    uint64_t id = next_sub_id_++;
    subscriptions_.push_back({id, event_name, std::move(handler), entity_id, once});
    event_to_subs_[event_name].push_back(id);
    return id;
}

void EventBus::unsubscribe(uint64_t subscription_id) {
    auto it = std::remove_if(subscriptions_.begin(), subscriptions_.end(),
        [subscription_id](const EventSubscription& sub) {
            return sub.id == subscription_id;
        });
    subscriptions_.erase(it, subscriptions_.end());
    rebuild_index();
}

void EventBus::unsubscribe_entity(uint64_t entity_id) {
    auto it = std::remove_if(subscriptions_.begin(), subscriptions_.end(),
        [entity_id](const EventSubscription& sub) {
            return sub.entity_id == entity_id;
        });
    subscriptions_.erase(it, subscriptions_.end());
    rebuild_index();
}

void EventBus::broadcast(const std::string& event_name, EventData data) {
    pending_queue_.push(EventInstance(event_name, std::move(data), current_tick_));
}

void EventBus::emit(const std::string& event_name, uint64_t source_entity, EventData data) {
    data["__source_entity"] = static_cast<int64_t>(source_entity);
    pending_queue_.push(EventInstance(event_name, std::move(data), current_tick_));
}

std::vector<EventInstance> EventBus::consume(const std::string& event_name) {
    std::vector<EventInstance> results;

    // Check the history for unconsumed events of this type
    for (auto& evt : event_history_) {
        if (evt.event_name == event_name && !evt.consumed) {
            evt.consumed = true;
            results.push_back(evt);
        }
    }

    return results;
}

std::optional<EventInstance> EventBus::consume_one(const std::string& event_name) {
    for (auto& evt : event_history_) {
        if (evt.event_name == event_name && !evt.consumed) {
            evt.consumed = true;
            return evt;
        }
    }
    return std::nullopt;
}

bool EventBus::has_pending(const std::string& event_name) const {
    for (const auto& evt : event_history_) {
        if (evt.event_name == event_name && !evt.consumed) {
            return true;
        }
    }
    return false;
}

void EventBus::dispatch() {
    // Process all pending events
    while (!pending_queue_.empty()) {
        EventInstance evt = std::move(pending_queue_.front());
        pending_queue_.pop();

        // Store in history
        event_history_.push_back(evt);

        // Find subscribers
        auto it = event_to_subs_.find(evt.event_name);
        if (it == event_to_subs_.end()) continue;

        std::vector<uint64_t> to_remove;

        for (uint64_t sub_id : it->second) {
            // Find the subscription
            for (auto& sub : subscriptions_) {
                if (sub.id == sub_id) {
                    sub.handler(evt);
                    if (sub.once) {
                        to_remove.push_back(sub_id);
                    }
                    break;
                }
            }
        }

        // Remove one-shot subscriptions
        for (uint64_t id : to_remove) {
            unsubscribe(id);
        }
    }
}

void EventBus::tick(uint64_t current_tick) {
    current_tick_ = current_tick;
}

const std::vector<EventInstance>& EventBus::history() const {
    return event_history_;
}

void EventBus::clear_history() {
    event_history_.clear();
}

size_t EventBus::pending_count() const {
    return pending_queue_.size();
}

size_t EventBus::subscriber_count() const {
    return subscriptions_.size();
}

size_t EventBus::subscriber_count(const std::string& event_name) const {
    auto it = event_to_subs_.find(event_name);
    if (it == event_to_subs_.end()) return 0;
    return it->second.size();
}

void EventBus::reset() {
    subscriptions_.clear();
    while (!pending_queue_.empty()) pending_queue_.pop();
    event_history_.clear();
    event_to_subs_.clear();
    next_sub_id_ = 1;
    current_tick_ = 0;
}

void EventBus::rebuild_index() {
    event_to_subs_.clear();
    for (const auto& sub : subscriptions_) {
        event_to_subs_[sub.event_name].push_back(sub.id);
    }
}

// ─── ScopedEventListener ───────────────────────────────────────────────────

ScopedEventListener::ScopedEventListener(EventBus& bus, const std::string& event_name,
                                          EventHandler handler, uint64_t entity_id)
    : bus_(bus)
{
    sub_id_ = bus_.subscribe(event_name, std::move(handler), entity_id);
}

ScopedEventListener::~ScopedEventListener() {
    bus_.unsubscribe(sub_id_);
}

} // namespace zpp
