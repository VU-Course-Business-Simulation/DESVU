/**
 * @file main.cpp
 * @brief Educational example of an M/M/1 queue with reneging
 *
 * This example demonstrates:
 * - Cancelling a scheduled event (a customer leaves unless service starts)
 * - Event scheduling (arrivals, departures and abandonments)
 * - Statistics collection (waiting time, queue length, abandonments)
 * - Running multiple runs for statistical accuracy
 * - Exporting the replication results to CSV
 *
 * M/M/1+M Queue Model:
 * - M: Markovian (exponential) interarrival times
 * - M: Markovian (exponential) service times
 * - 1: Single server
 * - +M: Markovian (exponential) patience of waiting customers. A customer
 *   whose patience runs out before service starts leaves the queue
 *   ("reneging")
 *
 * Learning Objectives:
 * 1. Scheduling an event that may never happen
 * 2. Cancelling an event when the situation changes
 * 3. Comparing simulation results with theoretical values
 */

#include <desvu/desvu.h>

#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>

#include "events.h"
#include "server.h"
#include "simulation_config.h"

/**
 * @brief Result structure returned by RunSimulation.
 */
struct SimRunResults {
  double mean_waiting_time;   ///< Mean waiting time of served customers
  double mean_queue_length;   ///< Mean queue length
  double fraction_abandoned;  ///< Fraction of customers who left the queue
};

/**
 * @brief Runs a single simulation run.
 *
 * @param config Simulation configuration
 * @param verbose Whether to print event log
 * @return Results of this run
 */
SimRunResults RunSimulation(SimulationConfig& config, bool verbose = false) {
  // Create simulator
  desvu::Simulator sim(verbose);

  // Create server
  Server server(sim, config);

  // Schedule first arrival
  double first_delay = config.NextInterarrivalTime();
  auto first_arrival =
      std::make_shared<ArrivalEvent>(first_delay, server, config);
  sim.Schedule(first_arrival);

  // Run simulation
  sim.Run(config.sim_time);

  // Get statistics from server
  auto& stats = server.GetStats();
  double mean_wait_time = stats.GetEvent("Waiting Time").Average();
  double mean_queue_length =
      stats.GetTimeWeighted("Queue Length").Average(config.sim_time);
  double fraction_abandoned = stats.GetEvent("Abandoned").Average();

  return SimRunResults{mean_wait_time, mean_queue_length, fraction_abandoned};
}

/**
 * @brief Prints theoretical results of the M/M/1 queue with reneging.
 *
 * With n customers in the system, the number goes up at rate λ and down at
 * rate μ + (n - 1)θ: one service and n - 1 waiting customers who may leave.
 * The stationary probabilities p_n follow from p_n = p_(n-1) λ / (μ + (n-1)θ),
 * and every waiting customer leaves at rate θ, so the fraction of customers
 * who leave equals θ times the mean queue length, divided by λ.
 *
 * @param arrival_rate Customer arrival rate (λ)
 * @param service_rate Service rate (μ)
 * @param patience_rate Rate at which waiting customers leave (θ)
 */
void PrintTheoreticalResults(double arrival_rate, double service_rate,
                             double patience_rate) {
  if (patience_rate <= 0.0) {
    std::cout << "\nNo reneging (θ <= 0), see simple_queue for M/M/1.\n";
    return;
  }

  // The terms p_n shrink quickly once (n - 1)θ exceeds λ, so a few thousand
  // states are more than enough
  const int kMaxCustomers = 10000;
  double p_n = 1.0;  // Unnormalized probability of n customers, p_0 = 1
  double total = 1.0;
  double queue_length_sum = 0.0;
  for (int n = 1; n <= kMaxCustomers; ++n) {
    p_n *= arrival_rate / (service_rate + (n - 1) * patience_rate);
    total += p_n;
    queue_length_sum += (n - 1) * p_n;
  }

  double theory_mean_queue = queue_length_sum / total;
  double theory_fraction_abandoned =
      patience_rate * theory_mean_queue / arrival_rate;

  std::cout << "\n\nTheoretical Values (M/M/1+M):\n";
  std::cout << std::fixed << std::setprecision(4);
  std::cout << "  Mean queue length: " << theory_mean_queue << "\n";
  std::cout << "  Fraction abandoned: " << theory_fraction_abandoned << "\n";
}

int main() {

  // Create simulation configuration
  SimulationConfig config(10000.0,  // sim_time
                          0.8,      // arrival_rate
                          1.0,      // service_rate
                          0.2,      // patience_rate
                          0         // random seed
  );

  // Run multiple simulation runs
  desvu::StatsCollector stats;
  const int num_runs = 100;
  for (int i = 0; i < num_runs; ++i) {

    // Run simulation with config with new seed i
    SimulationConfig run_config(config.sim_time, config.arrival_rate,
                                config.service_rate, config.patience_rate, i);
    auto run_stats = RunSimulation(run_config, false);

    // Store statistics from this run
    stats.Add("Mean Waiting Time", run_stats.mean_waiting_time);
    stats.Add("Mean Queue Length", run_stats.mean_queue_length);
    stats.Add("Fraction Abandoned", run_stats.fraction_abandoned);
  }

  std::cout << stats.Report(0.0);

  // Print theoretical comparison
  PrintTheoreticalResults(config.arrival_rate, config.service_rate,
                          config.patience_rate);

  // Write one row per replication to CSV for analysis in Excel or Python
  const std::filesystem::path csv_path =
      std::filesystem::absolute("results.csv");
  std::ofstream csv_file(csv_path);
  if (!csv_file) {
    std::cerr << "Could not write " << csv_path.string() << "\n";
    return 1;
  }
  stats.WriteCsv(csv_file);
  std::cout << "\nReplication results written to: " << csv_path.string()
            << "\n";

  return 0;
}
