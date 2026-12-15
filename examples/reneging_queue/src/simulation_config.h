#pragma once

#include <random>

/**
 * @brief Centralized configuration for the M/M/1 queue with reneging.
 *
 * Contains all timing parameters and random number generators
 * for the discrete event simulation.
 */
struct SimulationConfig {
  // Simulation parameters
  const double sim_time;       ///< Total simulation time
  const double arrival_rate;   ///< Customer arrival rate (λ)
  const double service_rate;   ///< Service rate (μ)
  const double patience_rate;  ///< Rate at which waiting customers leave (θ)

  // Random number generation per stream for Common Random Numbers
  std::mt19937 arrival_rng;   ///< RNG for arrivals
  std::mt19937 service_rng;   ///< RNG for service times
  std::mt19937 patience_rng;  ///< RNG for patience times

  // Specify distributions
  std::exponential_distribution<double> interarrival_dist;
  std::exponential_distribution<double> service_dist;
  std::exponential_distribution<double> patience_dist;

  /**
   * @brief Constructs simulation configuration for the M/M/1 queue with
   * reneging.
   *
   * Default values:
   * - Simulation time: 10000.0 time units
   * - Arrival rate (λ): 0.8 customers per time unit
   * - Service rate (μ): 1.0 customers per time unit
   * - Patience rate (θ): 0.2, so a waiting customer stays 5 time units on
   *   average before leaving
   *
   * @param sim_time Total time to run the simulation
   * @param arrival_rate Customer arrival rate (λ)
   * @param service_rate Service rate (μ)
   * @param patience_rate Rate at which waiting customers leave (θ)
   * @param seed Random seed for reproducibility (default: 42)
   */
  explicit SimulationConfig(double sim_time = 10000.0,
                            double arrival_rate = 0.8,
                            double service_rate = 1.0,
                            double patience_rate = 0.2, unsigned int seed = 42)
      : sim_time(sim_time),
        arrival_rate(arrival_rate),
        service_rate(service_rate),
        patience_rate(patience_rate),
        arrival_rng(seed),
        service_rng(seed + 11),   // + 11 to have different seeds
        patience_rng(seed + 23),  // + 23 to have different seeds
        interarrival_dist(arrival_rate),
        service_dist(service_rate),
        patience_dist(patience_rate) {}

  /**
   * @brief Generates next inter-arrival time from exponential distribution.
   * @return Random time until next customer arrival
   */
  double NextInterarrivalTime() { return interarrival_dist(arrival_rng); }

  /**
   * @brief Generates service time from exponential distribution.
   * @return Random service duration for a customer
   */
  double NextServiceTime() { return service_dist(service_rng); }

  /**
   * @brief Generates how long a waiting customer stays before leaving.
   * @return Random patience time for a customer
   */
  double NextPatienceTime() { return patience_dist(patience_rng); }
};
