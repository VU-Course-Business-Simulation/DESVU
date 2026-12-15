#include "server.h"

#include <algorithm>
#include <memory>
#include <stdexcept>
#include <string>

#include "events.h"

Server::Server(desvu::Simulator& sim, SimulationConfig& config)
    : is_busy_(false), next_customer_id_(0), config_(config), sim_(sim) {}

void Server::HandleArrival() {
  Customer customer(next_customer_id_++, sim_.Now());

  if (is_busy_) {
    // Server is busy - join the queue until service starts or patience ends
    customer.abandonment = std::make_shared<AbandonmentEvent>(
        config_.NextPatienceTime(), *this, customer.id);
    sim_.Schedule(customer.abandonment);
    queue_.push_back(customer);
    stats_.Update("Queue Length", sim_.Now(),
                  static_cast<double>(queue_.size()));
  } else {
    // Server is idle - start service immediately
    is_busy_ = true;
    stats_.Update("Server Utilization", sim_.Now(), 1.0);
    stats_.Add("Waiting Time", 0.0);
    stats_.Add("Abandoned", 0.0);

    ScheduleServiceCompletion();
  }
}

void Server::HandleServiceCompletion() {
  if (queue_.empty()) {
    // No one waiting - server becomes idle
    is_busy_ = false;
    stats_.Update("Server Utilization", sim_.Now(), 0.0);
  } else {
    // Serve next customer in queue, who no longer leaves
    Customer next_customer = queue_.front();
    queue_.pop_front();
    next_customer.abandonment->Cancel();
    stats_.Update("Queue Length", sim_.Now(),
                  static_cast<double>(queue_.size()));

    // Calculate and record waiting time
    double waiting_time = next_customer.WaitingTime(sim_.Now());
    stats_.Add("Waiting Time", waiting_time);
    stats_.Add("Abandoned", 0.0);

    ScheduleServiceCompletion();
  }
}

void Server::HandleAbandonment(std::size_t customer_id) {
  // The customer must still be waiting: the event is cancelled when service
  // starts
  auto position = std::find_if(
      queue_.begin(), queue_.end(),
      [customer_id](const Customer& c) { return c.id == customer_id; });
  if (position == queue_.end()) {
    throw std::logic_error("Server::HandleAbandonment: customer " +
                           std::to_string(customer_id) + " is not waiting");
  }
  queue_.erase(position);
  stats_.Update("Queue Length", sim_.Now(),
                static_cast<double>(queue_.size()));
  stats_.Add("Abandoned", 1.0);
}

void Server::ScheduleServiceCompletion() {
  double service_time = config_.NextServiceTime();
  auto completion =
      std::make_shared<ServiceCompletionEvent>(service_time, *this);
  sim_.Schedule(completion);
}
