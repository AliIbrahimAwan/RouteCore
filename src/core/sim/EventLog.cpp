#include "EventLog.h"
#include <utility>

void EventLog::add(int tick, EventType type, const std::string& text, double timeMs) {
    events_.push_back({timeMs, tick, type, text});
    if (listener_) listener_(events_.back());
}

const std::vector<Event>& EventLog::all() const { return events_; }
void EventLog::clear() { events_.clear(); }
void EventLog::setListener(std::function<void(const Event&)> fn) { listener_ = std::move(fn); }
