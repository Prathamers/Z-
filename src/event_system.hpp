#pragma once

#include <any>
#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <queue>
#include <string>
#include <unordered_map>
#include <variant>
#include <vector>


namespace zpp {

// ─── Event Data ─────────────────────────────────────────────────────────────

using EventFieldValue = std::variant<int64_t, double, bool, std::string>;
using EventData = std::unordered_map<std::string, EventFieldValue>;

struct EventInstance {
  std::string event_name;
  EventData data;
  uint64_t tick_emitted;
  bool consumed;

  EventInstance() : tick_emitted(0), consumed(false) {}
  EventInstance(const std::string &name, EventData d, uint64_t tick)
      : event_name(name), data(std::move(d)), tick_emitted(tick),
        consumed(false) {}
};

// ─── Event Handler ──────────────────────────────────────────────────────────

using EventHandler = std::function<void(const EventInstance &)>;

struct EventSubscription {
  uint64_t id;
  std::string event_name;
  EventHandler handler;
  uint64_t entity_id; // 0 = global handler
  bool once;          // If true, unsubscribe after first invocation
};

// ─── Event Bus ──────────────────────────────────────────────────────────────
// Built into the runtime, not a library add-on.
// Supports:
// - broadcast(): push event to all subscribers
// - emit(): push event with source entity context
// - consume(): consume events (marks as consumed, prevents re-delivery)
// - Deferred delivery: events are queued and dispatched at tick boundaries
// - Event history for replay/debugging

class EventBus {
public:
  EventBus();
  ~EventBus();

  // ── Subscribe/Unsubscribe ──
  uint64_t subscribe(const std::string &event_name, EventHandler handler,
                     uint64_t entity_id = 0, bool once = false);
  void unsubscribe(uint64_t subscription_id);
  void unsubscribe_entity(uint64_t entity_id);

  // ── Emit Events ──
  void broadcast(const std::string &event_name, EventData data = {});
  void emit(const std::string &event_name, uint64_t source_entity,
            EventData data = {});

  // ── Consume ──
  // Returns all unconsumed events of the given type, marking them consumed
  std::vector<EventInstance> consume(const std::string &event_name);

  // Returns the most recent unconsumed event of the given type
  std::optional<EventInstance> consume_one(const std::string &event_name);

  // Check if there are pending events of a given type
  bool has_pending(const std::string &event_name) const;

  // ── Tick Processing ──
  // Dispatch all queued events to subscribers. Called once per tick.
  void dispatch();

  // Advance the tick counter
  void tick(uint64_t current_tick);

  // ── History (for debugging/replay) ──
  const std::vector<EventInstance> &history() const;
  void clear_history();

  // ── Stats ──
  size_t pending_count() const;
  size_t subscriber_count() const;
  size_t subscriber_count(const std::string &event_name) const;

  // ── Reset ──
  void reset();

private:
  uint64_t next_sub_id_;
  uint64_t current_tick_;

  std::vector<EventSubscription> subscriptions_;
  std::queue<EventInstance> pending_queue_;
  std::vector<EventInstance> event_history_;

  // Index for fast lookup
  std::unordered_map<std::string, std::vector<uint64_t>> event_to_subs_;

  void rebuild_index();
};

// ─── Scoped Event Listener ─────────────────────────────────────────────────
// RAII: automatically unsubscribes when it goes out of scope

class ScopedEventListener {
public:
  ScopedEventListener(EventBus &bus, const std::string &event_name,
                      EventHandler handler, uint64_t entity_id = 0);
  ~ScopedEventListener();

  ScopedEventListener(const ScopedEventListener &) = delete;
  ScopedEventListener &operator=(const ScopedEventListener &) = delete;

  uint64_t id() const { return sub_id_; }

private:
  EventBus &bus_;
  uint64_t sub_id_;
};

} // namespace zpp
