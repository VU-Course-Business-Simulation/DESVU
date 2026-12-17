#pragma once

#include <algorithm>
#include <cstddef>
#include <iomanip>
#include <iostream>
#include <memory>
#include <queue>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "event.h"

namespace desvu {

/**
 * @brief Internal implementation details (not part of public API).
 */
namespace detail {

/**
 * @brief An event in the priority queue, with its execution time and a
 * unique ID in order of scheduling.
 */
struct ScheduledEvent {
  double time;
  std::size_t id;
  std::shared_ptr<Event> event;

  /**
   * @brief Ordering for std::priority_queue, which puts the largest element
   * on top. The comparison is reversed, so the earliest time comes first;
   * equal times run in order of scheduling (lower ID first).
   */
  bool operator<(const ScheduledEvent& other) const {
    if (time != other.time) return time > other.time;
    return id > other.id;
  }
};

}  // namespace detail

/**
 * @brief Discrete event simulator.
 *
 * Manages simulation time and executes events in chronological order.
 * Events are scheduled with delays and executed by the simulator.
 */
class Simulator {
 public:
  /// Number of decimals of the times in the event log and PrintEventList.
  int time_decimals = 2;

  /**
   * @brief Constructs a new Simulator.
   * @param log_events Whether to log events to console
   */
  explicit Simulator(bool log_events = false)
      : time_(0.0), log_events_(log_events), event_counter_(0) {}

  /**
   * @brief Returns the current simulation time.
   * @return Current time
   */
  double Now() const { return time_; }

  /**
   * @brief Schedules an event for future execution.
   *
   * The event will execute at time Now() + event->Delay().
   *
   * @param event Shared pointer to the event to schedule
   */
  void Schedule(std::shared_ptr<Event> event) {
    event->time_ = time_ + event->delay_;
    event_queue_.push({event->time_, event_counter_++, std::move(event)});
  }

  /**
   * @brief Runs the simulation.
   *
   * Processes events in chronological order until the queue is empty
   * or the time limit is reached.
   *
   * The clock ends at until (or at the last event if unlimited). Later
   * events stay queued, so a next Run() continues the simulation.
   *
   * @param until Maximum simulation time (-1.0 for unlimited)
   * @throws std::invalid_argument if until lies before the current time
   */
  void Run(double until = -1.0) {
    const bool has_time_limit = until >= 0.0;
    if (has_time_limit && until < time_)
      throw std::invalid_argument("Simulator::Run: until lies before Now()");

    while (!event_queue_.empty()) {
      if (has_time_limit && event_queue_.top().time > until) break;

      auto [event_time, id, event] = event_queue_.top();
      event_queue_.pop();

      if (event->IsCancelled()) continue;

      time_ = event_time;

      if (log_events_)
        std::cout << EventLine(time_, TimeWidth(), *event) << "\n";

      event->Action(*this);
    }

    if (has_time_limit) time_ = until;
  }

  /**
   * @brief Prints all events in the event list, in the order they will be
   * executed: by time, and in order of scheduling for equal times.
   *
   * Cancelled events are still in the list until their time comes, so they
   * are printed as well, marked with "(cancelled)". All times are padded to
   * the longest one, so the list lines up. The event list itself is not
   * changed.
   *
   * @param out Stream to print to
   */
  void PrintEventList(std::ostream& out = std::cout) const {
    // Take the events from a copy, so the simulation is not changed
    std::vector<detail::ScheduledEvent> events;
    for (auto queue = event_queue_; !queue.empty(); queue.pop())
      events.push_back(queue.top());

    // Pad every time to the longest one, so the list lines up
    int width = TimeWidth();
    for (const auto& scheduled : events)
      width = std::max(width,
                       static_cast<int>(FormatTime(scheduled.time, 0).size()));

    std::ostringstream text;
    text << "Event list at t=" << FormatTime(time_, 0) << ":\n";
    if (events.empty()) text << "  (empty)\n";
    for (const auto& [time, id, event] : events) {
      text << "  " << EventLine(time, width, *event);
      if (event->IsCancelled()) text << " (cancelled)";
      text << "\n";
    }
    out << text.str();
  }

 private:
  double time_;                ///< Current simulation time
  bool log_events_;            ///< Whether to log events to console
  std::size_t event_counter_;  ///< Counter for unique event IDs
  std::priority_queue<detail::ScheduledEvent> event_queue_;

  /**
   * @brief Returns the minimum width of a printed time: 4 digits, then a
   * decimal point and the decimals if there are any.
   */
  int TimeWidth() const {
    return time_decimals > 0 ? 4 + 1 + time_decimals : 4;
  }

  /**
   * @brief Formats a time with time_decimals decimals, padded with spaces
   * to at least width characters. A separate stream keeps std::cout's
   * format unchanged.
   */
  std::string FormatTime(double time, int width) const {
    std::ostringstream text;
    text << std::fixed << std::setprecision(time_decimals) << std::setw(width)
         << time;
    return text.str();
  }

  /**
   * @brief Formats an event as "t=<time> | <ToString()>", the line format of
   * the event log and PrintEventList.
   */
  std::string EventLine(double time, int width, const Event& event) const {
    return "t=" + FormatTime(time, width) + " | " + event.ToString();
  }
};

}  // namespace desvu
