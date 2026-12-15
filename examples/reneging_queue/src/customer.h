#pragma once

#include <desvu/desvu.h>

#include <cstddef>
#include <memory>

/**
 * @brief Represents a customer in the queueing system.
 *
 * Stores information about a customer including their arrival time and, while
 * the customer waits, the event at which they will leave the queue.
 */
class Customer {
 public:
  std::size_t id;       ///< Unique customer number
  double arrival_time;  ///< Time when customer arrived

  /// Scheduled abandonment of a waiting customer, cancelled when service starts
  std::shared_ptr<desvu::Event> abandonment;

  /**
   * @brief Constructs a customer with given number and arrival time.
   * @param id Unique customer number
   * @param arrival_time Time when customer entered the system
   */
  Customer(std::size_t id, double arrival_time)
      : id(id), arrival_time(arrival_time) {}

  /**
   * @brief Calculates waiting time based on current time.
   * @param current_time Current simulation time
   * @return Time spent waiting in queue
   */
  double WaitingTime(double current_time) const {
    return current_time - arrival_time;
  }
};
