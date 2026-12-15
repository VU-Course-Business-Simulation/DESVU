#include "events.h"

#include <memory>

void ArrivalEvent::Action(desvu::Simulator& sim) {
  // Delegate the new customer to the server
  server_.HandleArrival();

  // Schedule next arrival
  double next_interarrival = config_.NextInterarrivalTime();
  auto next_arrival =
      std::make_shared<ArrivalEvent>(next_interarrival, server_, config_);
  sim.Schedule(next_arrival);
}

void ServiceCompletionEvent::Action(desvu::Simulator& /*sim*/) {
  server_.HandleServiceCompletion();
}

void AbandonmentEvent::Action(desvu::Simulator& /*sim*/) {
  server_.HandleAbandonment(customer_id_);
}
