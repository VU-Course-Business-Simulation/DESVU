/**
 * @file test_stats_collector.cpp
 * @brief Unit tests for the StatsCollector class
 */

#include <desvu/desvu.h>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers.hpp>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

using namespace desvu;

// Test basic construction
TEST_CASE("StatsCollector construction", "[stats_collector]") {
  StatsCollector collector;
  REQUIRE_FALSE(collector.HasEvent("Test"));
  REQUIRE_FALSE(collector.HasTimeWeighted("Test"));
}

// Test adding event-based observations
TEST_CASE("StatsCollector add event-based observations", "[stats_collector]") {
  StatsCollector collector;

  collector.Add("Waiting Time", 5.0);
  collector.Add("Waiting Time", 7.0);
  collector.Add("Waiting Time", 3.0);

  REQUIRE(collector.HasEvent("Waiting Time"));

  const EventStats& stats = collector.GetEvent("Waiting Time");
  REQUIRE(stats.Count() == 3);
  REQUIRE(stats.Average() == 5.0);
}

// Test adding time-weighted observations
TEST_CASE("StatsCollector add time-weighted observations",
          "[stats_collector]") {
  StatsCollector collector;

  collector.Update("Queue Length", 0.0, 0.0);
  collector.Update("Queue Length", 2.0, 5.0);
  collector.Update("Queue Length", 5.0, 3.0);

  REQUIRE(collector.HasTimeWeighted("Queue Length"));

  const TimeWeightedStats& stats = collector.GetTimeWeighted("Queue Length");
  REQUIRE(stats.Count() == 4);  // Constructor + 3 updates
  REQUIRE(stats.LastValue() == 3.0);
}

// Test automatic creation of statistics
TEST_CASE("StatsCollector automatic creation", "[stats_collector]") {
  StatsCollector collector;

  // First call should create the statistic
  collector.Add("New Stat", 10.0);
  REQUIRE(collector.HasEvent("New Stat"));

  // Second call should use existing statistic
  collector.Add("New Stat", 20.0);

  const EventStats& stats = collector.GetEvent("New Stat");
  REQUIRE(stats.Count() == 2);
}

// Test multiple statistics
TEST_CASE("StatsCollector multiple statistics", "[stats_collector]") {
  StatsCollector collector;

  collector.Add("Stat A", 1.0);
  collector.Add("Stat B", 2.0);
  collector.Update("Stat C", 0.0, 5.0);
  collector.Update("Stat D", 0.0, 10.0);

  REQUIRE(collector.HasEvent("Stat A"));
  REQUIRE(collector.HasEvent("Stat B"));
  REQUIRE(collector.HasTimeWeighted("Stat C"));
  REQUIRE(collector.HasTimeWeighted("Stat D"));
  REQUIRE_FALSE(collector.HasEvent("Stat C"));
  REQUIRE_FALSE(collector.HasTimeWeighted("Stat A"));
}

// Test getting non-existent statistics
TEST_CASE("StatsCollector get non-existent", "[stats_collector]") {
  StatsCollector collector;

  REQUIRE_THROWS_AS(collector.GetEvent("NonExistent"), std::out_of_range);
  REQUIRE_THROWS_AS(collector.GetTimeWeighted("NonExistent"),
                    std::out_of_range);
}

// Test getting event-based names
TEST_CASE("StatsCollector get event-based names", "[stats_collector]") {
  StatsCollector collector;

  collector.Add("Waiting Time", 5.0);
  collector.Add("Service Time", 3.0);
  collector.Add("Interarrival Time", 2.0);

  auto names = collector.EventNames();
  REQUIRE(names.size() == 3);

  // Check all names are present (order not guaranteed with unordered_map)
  bool has_waiting = false, has_service = false, has_interarrival = false;
  for (const auto& name : names) {
    if (name == "Waiting Time") has_waiting = true;
    if (name == "Service Time") has_service = true;
    if (name == "Interarrival Time") has_interarrival = true;
  }
  REQUIRE(has_waiting);
  REQUIRE(has_service);
  REQUIRE(has_interarrival);
}

// Test getting time-weighted names
TEST_CASE("StatsCollector get time-weighted names", "[stats_collector]") {
  StatsCollector collector;

  collector.Update("Queue Length", 0.0, 0.0);
  collector.Update("Server Utilization", 0.0, 0.0);

  auto names = collector.TimeWeightedNames();
  REQUIRE(names.size() == 2);

  bool has_queue = false, has_util = false;
  for (const auto& name : names) {
    if (name == "Queue Length") has_queue = true;
    if (name == "Server Utilization") has_util = true;
  }
  REQUIRE(has_queue);
  REQUIRE(has_util);
}

// Test report generation
TEST_CASE("StatsCollector report generation", "[stats_collector]") {
  StatsCollector collector;

  collector.Add("Waiting Time", 5.0);
  collector.Add("Waiting Time", 10.0);
  collector.Update("Queue Length", 0.0, 0.0);
  collector.Update("Queue Length", 5.0, 2.0);

  std::string report = collector.Report(10.0);

  // Check report contains key elements
  REQUIRE(report.find("Statistics Report") != std::string::npos);
  REQUIRE(report.find("Waiting Time") != std::string::npos);
  REQUIRE(report.find("Queue Length") != std::string::npos);
}

// Test empty report
TEST_CASE("StatsCollector empty report", "[stats_collector]") {
  StatsCollector collector;

  std::string report = collector.Report(10.0);
  REQUIRE(report.find("Statistics Report") != std::string::npos);
}

// Test mixed event-based and time-weighted
TEST_CASE("StatsCollector mixed statistics", "[stats_collector]") {
  StatsCollector collector;

  // Add several event-based
  collector.Add("Waiting Time", 5.0);
  collector.Add("Service Time", 3.0);

  // Add several time-weighted
  collector.Update("Queue Length", 0.0, 0.0);
  collector.Update("Server Busy", 0.0, 0.0);

  REQUIRE(collector.EventNames().size() == 2);
  REQUIRE(collector.TimeWeightedNames().size() == 2);

  REQUIRE_NOTHROW(collector.GetEvent("Waiting Time"));
  REQUIRE_NOTHROW(collector.GetTimeWeighted("Queue Length"));
  REQUIRE_THROWS_AS(collector.GetTimeWeighted("Waiting Time"),
                    std::out_of_range);
  REQUIRE_THROWS_AS(collector.GetEvent("Queue Length"), std::out_of_range);
}

// Test realistic simulation scenario
TEST_CASE("StatsCollector realistic simulation scenario", "[stats_collector]") {
  StatsCollector stats;

  // Simulate a queue system with two customers

  // Customer 1 arrives at time 1.5
  stats.Add("Interarrival Time", 1.5);
  stats.Add("Waiting Time", 0.0);
  stats.Add("Service Time", 4.0);

  // Customer 2 arrives at time 4.0
  stats.Add("Interarrival Time", 2.5);
  stats.Add("Service Time", 2.0);
  stats.Update("Queue Length", 4.0, 1);
  stats.Update("Queue Length", 5.5, 0);
  stats.Add("Waiting Time", 1.5);  // Waits 1.0 time units

  // Verify statistics exist
  REQUIRE(stats.HasEvent("Waiting Time"));
  REQUIRE(stats.HasEvent("Service Time"));
  REQUIRE(stats.HasEvent("Interarrival Time"));
  REQUIRE(stats.HasTimeWeighted("Queue Length"));

  // Verify counts
  const auto& waiting = stats.GetEvent("Waiting Time");
  REQUIRE(waiting.Count() == 2);

  const auto& queue = stats.GetTimeWeighted("Queue Length");
  REQUIRE(queue.Count() == 3);  // Constructor + 2 updates

  // Generate report
  std::string report = stats.Report(10.0);
  REQUIRE_FALSE(report.empty());
}

// Test that adding time-weighted observation with backward time throws error
TEST_CASE("StatsCollector backward time error", "[stats_collector]") {
  StatsCollector collector;

  collector.Update("Queue Length", 0.0, 0);
  collector.Update("Queue Length", 5.0, 3);

  // Trying to add at time 3.0 (before previous time 5.0) should throw
  REQUIRE_THROWS_AS(collector.Update("Queue Length", 3.0, 2),
                    std::invalid_argument);

  // Adding at same time should work (time >= last_time)
  collector.Update("Queue Length", 5.0, 4);

  // Adding at later time should work
  collector.Update("Queue Length", 7.0, 1);

  const auto& queue = collector.GetTimeWeighted("Queue Length");
  REQUIRE(queue.Count() == 5);  // Constructor + 4 successful updates
}

// Writes the collector's CSV to a string
static std::string CsvOf(const StatsCollector& collector) {
  std::ostringstream out;
  collector.WriteCsv(out);
  return out.str();
}

// Test CSV with one column per statistic and one observation per row
TEST_CASE("StatsCollector CSV columns and rows", "[stats_collector]") {
  StatsCollector collector;
  collector.Add("Waiting Time", 1.5);
  collector.Add("Queue Length", 3.0);
  collector.Add("Waiting Time", 2.5);
  collector.Add("Queue Length", 4.0);

  // Columns are sorted by name, so the order does not depend on hashing
  REQUIRE(CsvOf(collector) ==
          "Queue Length,Waiting Time\n"
          "3,1.5\n"
          "4,2.5\n");
}

// Test that shorter columns are padded with empty cells
TEST_CASE("StatsCollector CSV uneven counts", "[stats_collector]") {
  StatsCollector collector;
  collector.Add("A", 1.0);
  collector.Add("A", 2.0);
  collector.Add("B", 3.0);

  REQUIRE(CsvOf(collector) ==
          "A,B\n"
          "1,3\n"
          "2,\n");
}

// Test that values keep full double precision
TEST_CASE("StatsCollector CSV full precision", "[stats_collector]") {
  StatsCollector collector;
  const double value = 1.0 / 3.0;
  collector.Add("X", value);

  std::istringstream csv(CsvOf(collector));
  std::string header, cell;
  std::getline(csv, header);
  std::getline(csv, cell);
  REQUIRE(std::stod(cell) == value);  // Exact round trip
}

// Test that names with commas or quotes are quoted
TEST_CASE("StatsCollector CSV quotes names", "[stats_collector]") {
  StatsCollector collector;
  collector.Add("Wait, queue \"1\"", 1.0);

  REQUIRE(CsvOf(collector) ==
          "\"Wait, queue \"\"1\"\"\"\n"
          "1\n");
}

// Test that time-weighted statistics are not written and empty gives no CSV
TEST_CASE("StatsCollector CSV only event-based", "[stats_collector]") {
  StatsCollector collector;
  collector.Update("Queue Length", 1.0, 2.0);

  REQUIRE(CsvOf(collector).empty());
}

// Test that a missing statistic gives an error message naming it
TEST_CASE("StatsCollector get missing statistic message", "[stats_collector]") {
  StatsCollector collector;
  REQUIRE_THROWS_WITH(collector.GetEvent("Waitng Time"),
                      "StatsCollector::GetEvent: no event-based statistic "
                      "named 'Waitng Time'");
  REQUIRE_THROWS_WITH(collector.GetTimeWeighted("Queue"),
                      "StatsCollector::GetTimeWeighted: no time-weighted "
                      "statistic named 'Queue'");
}

// Test that a copy is independent of the original
TEST_CASE("StatsCollector copy", "[stats_collector]") {
  StatsCollector original;
  original.Add("Waiting Time", 1.0);
  original.Update("Queue Length", 0.0, 2.0);

  StatsCollector copy = original;
  copy.Add("Waiting Time", 3.0);

  REQUIRE(copy.GetEvent("Waiting Time").Count() == 2);
  REQUIRE(original.GetEvent("Waiting Time").Count() == 1);
  REQUIRE(copy.GetTimeWeighted("Queue Length").LastValue() == 2.0);
}

// Test that a collector can be moved, e.g. into a container
TEST_CASE("StatsCollector move", "[stats_collector]") {
  StatsCollector stats;
  stats.Add("Waiting Time", 4.0);

  std::vector<StatsCollector> runs;
  runs.push_back(std::move(stats));

  REQUIRE(runs[0].GetEvent("Waiting Time").Average() == 4.0);
}

// Test that a reference stays valid when more statistics are added
TEST_CASE("StatsCollector reference stays valid", "[stats_collector]") {
  StatsCollector stats;
  stats.Add("Waiting Time", 1.0);
  const EventStats& waiting = stats.GetEvent("Waiting Time");

  for (int i = 0; i < 1000; ++i) stats.Add("Stat " + std::to_string(i), 0.0);
  stats.Add("Waiting Time", 3.0);

  REQUIRE(&waiting == &stats.GetEvent("Waiting Time"));
  REQUIRE(waiting.Count() == 2);
}
