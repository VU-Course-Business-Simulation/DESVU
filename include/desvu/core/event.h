#pragma once

#include <string>

namespace desvu {

// Forward declaration
class Simulator;

/**
 * @brief Abstract base class for simulation events.
 *
 * Events represent actions that occur at specific simulation times.
 * Derived classes must implement the Action() method.
 */
class Event {
 private:
  double delay_;     ///< Delay from scheduling time
  double time_;      ///< Absolute time of execution (set by Simulator)
  bool cancelled_;   ///< Skip execution if true
  friend Simulator;  // Simulator::Schedule sets time_

 public:
  /**
   * @brief Constructs an event with the specified delay.
   * @param delay Time delay from scheduling to execution
   */
  explicit Event(double delay)
      : delay_(delay), time_(0.0), cancelled_(false) {}

  virtual ~Event() = default;

  /**
   * @return Delay from scheduling to execution
   */
  double Delay() const { return delay_; }

  /**
   * @return Absolute execution time, set when the event is scheduled
   * (0 before that)
   */
  double Time() const { return time_; }

  /**
   * @return Whether Cancel() was called
   */
  bool IsCancelled() const { return cancelled_; }

  /**
   * @brief Cancels this event, preventing its execution.
   *
   * The event is not removed from the simulator's internal event queue.
   * Instead, when the simulator dequeues this event at its scheduled time,
   * it will detect that the event is cancelled and skip calling Action().
   */
  void Cancel() { cancelled_ = true; }

  /**
   * @brief Executes the event action.
   * @param sim Reference to the simulator
   */
  virtual void Action(Simulator& sim) = 0;

  /**
   * @brief Returns a string representation of the event.
   * @return String describing the event
   */
  virtual std::string ToString() const { return "Event()"; }
};

}  // namespace desvu
