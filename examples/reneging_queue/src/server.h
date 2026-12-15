#pragma once

#include <desvu/desvu.h>

#include <cstddef>
#include <deque>

#include "customer.h"
#include "simulation_config.h"

/**
 * @brief Manages the server and customer queue.
 *
 * The Server class encapsulates the queue management logic,
 * tracking whether the server is busy, and handling customer
 * arrivals, service completions and customers who leave the queue
 * before their service starts. It also owns and manages its own
 * statistics collection.
 */
class Server {
 private:
  std::deque<Customer> queue_;      ///< FIFO queue of waiting customers
  bool is_busy_;                    ///< Whether server is currently serving
  std::size_t next_customer_id_;    ///< Number for the next customer
  SimulationConfig& config_;        ///< Reference to simulation config.
  desvu::Simulator& sim_;           ///< Reference to simulator
  desvu::StatsCollector stats_;     ///< Statistics collector

 public:
  /**
   * @brief Constructs a server.
   * @param sim Reference to the simulator
   * @param config Reference to simulation configuration
   */
  Server(desvu::Simulator& sim, SimulationConfig& config);

  /**
   * @brief Handles a customer arrival.
   *
   * If the server is idle, starts service immediately.
   * Otherwise, adds the customer to the waiting queue and schedules
   * the moment at which the customer runs out of patience.
   */
  void HandleArrival();

  /**
   * @brief Handles service completion.
   *
   * If queue is empty, server becomes idle.
   * Otherwise, starts serving the next customer in queue and cancels
   * that customer's abandonment.
   */
  void HandleServiceCompletion();

  /**
   * @brief Handles a waiting customer who runs out of patience.
   *
   * Removes the customer from the queue.
   *
   * @param customer_id Number of the customer who leaves
   * @throws std::logic_error if that customer is not waiting
   */
  void HandleAbandonment(std::size_t customer_id);

  /**
   * @brief Schedules a service completion event.
   *
   * Generates a service time and schedules a departure event
   * for when the current customer completes service.
   */
  void ScheduleServiceCompletion();

  /**
   * @brief Returns the current queue length.
   * @return Number of customers waiting in queue
   */
  std::size_t QueueLength() const { return queue_.size(); }

  /**
   * @brief Checks if the server is busy.
   * @return true if server is serving a customer
   */
  bool IsBusy() const { return is_busy_; }

  /**
   * @brief Gets the statistics collector.
   * @return Reference to the statistics collector
   */
  desvu::StatsCollector& GetStats() { return stats_; }
};
