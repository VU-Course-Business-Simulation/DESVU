#pragma once

#include <desvu/desvu.h>

#include <cstddef>
#include <string>

#include "server.h"
#include "simulation_config.h"

/**
 * @brief Customer arrival event.
 *
 * When a customer arrives:
 * 1. Delegate to Server
 * 2. Schedule the next arrival
 */
class ArrivalEvent : public desvu::Event {
 private:
  Server& server_;            ///< Reference to the server
  SimulationConfig& config_;  ///< Reference to simulation configuration

 public:
  /**
   * @brief Constructs an arrival event.
   * @param delay Time until this event occurs
   * @param server Reference to the server
   * @param config Reference to simulation configuration
   */
  ArrivalEvent(double delay, Server& server, SimulationConfig& config)
      : Event(delay), server_(server), config_(config) {}

  void Action(desvu::Simulator& sim) override;
  std::string ToString() const override { return "Arrival"; }
};

/**
 * @brief Service completion event.
 *
 * Delegate to Server to handle service completion.
 */
class ServiceCompletionEvent : public desvu::Event {
 private:
  Server& server_;  ///< Reference to the server

 public:
  /**
   * @brief Constructs a service completion event.
   * @param delay Time until this event occurs
   * @param server Reference to the server
   */
  ServiceCompletionEvent(double delay, Server& server)
      : Event(delay), server_(server) {}

  void Action(desvu::Simulator& sim) override;
  std::string ToString() const override { return "ServiceCompletion"; }
};

/**
 * @brief Abandonment event: a waiting customer runs out of patience.
 *
 * Scheduled when a customer joins the queue. If service starts first,
 * the Server cancels this event, so it only runs for customers who are
 * still waiting. Delegate to Server to remove the customer.
 */
class AbandonmentEvent : public desvu::Event {
 private:
  Server& server_;           ///< Reference to the server
  std::size_t customer_id_;  ///< Number of the waiting customer

 public:
  /**
   * @brief Constructs an abandonment event.
   * @param delay Patience time of the customer
   * @param server Reference to the server
   * @param customer_id Number of the waiting customer
   */
  AbandonmentEvent(double delay, Server& server, std::size_t customer_id)
      : Event(delay), server_(server), customer_id_(customer_id) {}

  void Action(desvu::Simulator& sim) override;
  std::string ToString() const override { return "Abandonment"; }
};
