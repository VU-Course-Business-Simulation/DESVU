/**
 * @file test_simulator.cpp
 * @brief Unit tests for the Simulator class
 */

#include <desvu/desvu.h>

#include <catch2/catch_test_macros.hpp>
#include <iostream>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

using namespace desvu;

// Simple test event that records when it executes
class TestEvent : public Event {
 public:
  double* execution_time;

  explicit TestEvent(double delay, double* exec_time)
      : Event(delay), execution_time(exec_time) {}

  void Action(Simulator& sim) override { *execution_time = sim.Now(); }
};

// Event that schedules another event
class ChainEvent : public Event {
 public:
  int* counter;
  int max_count;

  ChainEvent(double delay, int* cnt, int max)
      : Event(delay), counter(cnt), max_count(max) {}

  void Action(Simulator& sim) override {
    (*counter)++;
    if (*counter < max_count) {
      sim.Schedule(std::make_shared<ChainEvent>(1.0, counter, max_count));
    }
  }
};

// Event that records its execution time and reschedules itself after a fixed
// interval, like an arrival process
class RecurringEvent : public Event {
 public:
  std::vector<double>* execution_times;
  double interval;

  RecurringEvent(double delay, std::vector<double>* times, double interval)
      : Event(delay), execution_times(times), interval(interval) {}

  void Action(Simulator& sim) override {
    execution_times->push_back(sim.Now());
    sim.Schedule(
        std::make_shared<RecurringEvent>(interval, execution_times, interval));
  }
};

// Event with a name, which records the order in which events execute
class NamedEvent : public Event {
 public:
  std::string name;
  std::vector<std::string>* executed;

  NamedEvent(double delay, std::string event_name,
             std::vector<std::string>* executed_names)
      : Event(delay), name(std::move(event_name)), executed(executed_names) {}

  void Action(Simulator& /*sim*/) override { executed->push_back(name); }

  std::string ToString() const override { return name; }
};

// Test basic simulator creation and time
TEST_CASE("Simulator initial time", "[simulator]") {
  Simulator sim;
  REQUIRE(sim.Now() == 0.0);
}

// Test single event scheduling and execution
TEST_CASE("Simulator single event", "[simulator]") {
  Simulator sim;
  double exec_time = -1.0;

  sim.Schedule(std::make_shared<TestEvent>(5.0, &exec_time));
  sim.Run();

  REQUIRE(exec_time == 5.0);
  REQUIRE(sim.Now() == 5.0);
}

// Test multiple events execute in correct order
TEST_CASE("Simulator event order", "[simulator]") {
  Simulator sim;
  double exec_time1 = -1.0, exec_time2 = -1.0, exec_time3 = -1.0;

  sim.Schedule(std::make_shared<TestEvent>(10.0, &exec_time1));
  sim.Schedule(std::make_shared<TestEvent>(5.0, &exec_time2));
  sim.Schedule(std::make_shared<TestEvent>(15.0, &exec_time3));

  sim.Run();

  REQUIRE(exec_time2 == 5.0);  // Second scheduled, first executed
  REQUIRE(exec_time1 == 10.0);
  REQUIRE(exec_time3 == 15.0);
  REQUIRE(sim.Now() == 15.0);
}

// Test events scheduled at same time execute in schedule order
TEST_CASE("Simulator simultaneous events", "[simulator]") {
  Simulator sim;
  double exec_time1 = -1.0, exec_time2 = -1.0;

  sim.Schedule(std::make_shared<TestEvent>(5.0, &exec_time1));
  sim.Schedule(std::make_shared<TestEvent>(5.0, &exec_time2));

  sim.Run();

  REQUIRE(exec_time1 == 5.0);
  REQUIRE(exec_time2 == 5.0);
}

// Test run with time limit
TEST_CASE("Simulator run with time limit", "[simulator]") {
  Simulator sim;
  double exec_time1 = -1.0, exec_time2 = -1.0;

  sim.Schedule(std::make_shared<TestEvent>(5.0, &exec_time1));
  sim.Schedule(std::make_shared<TestEvent>(15.0, &exec_time2));

  sim.Run(10.0);  // Stop before second event

  REQUIRE(exec_time1 == 5.0);
  REQUIRE(exec_time2 == -1.0);  // Not executed
  REQUIRE(sim.Now() == 10.0);
}

// Test that the clock ends at the time limit when events run out before it
TEST_CASE("Simulator run with time limit after last event", "[simulator]") {
  Simulator sim;
  double exec_time = -1.0;

  sim.Schedule(std::make_shared<TestEvent>(5.0, &exec_time));
  sim.Run(10.0);

  REQUIRE(exec_time == 5.0);
  REQUIRE(sim.Now() == 10.0);
}

// Test that a time limit advances the clock even without any events
TEST_CASE("Simulator empty run with time limit", "[simulator]") {
  Simulator sim;
  sim.Run(10.0);
  REQUIRE(sim.Now() == 10.0);
}

// Test that a later Run continues where the previous Run stopped
TEST_CASE("Simulator continues over multiple runs", "[simulator]") {
  Simulator sim;
  std::vector<double> times;
  sim.Schedule(std::make_shared<RecurringEvent>(4.0, &times, 4.0));

  sim.Run(10.0);
  REQUIRE(times == std::vector<double>{4.0, 8.0});
  REQUIRE(sim.Now() == 10.0);

  sim.Run(20.0);  // The event at t=12 must not have been lost
  REQUIRE(times == std::vector<double>{4.0, 8.0, 12.0, 16.0, 20.0});
  REQUIRE(sim.Now() == 20.0);
}

// Test that splitting a run gives the same events as a single run
TEST_CASE("Simulator split run equals single run", "[simulator]") {
  Simulator split_sim;
  std::vector<double> split_times;
  split_sim.Schedule(std::make_shared<RecurringEvent>(4.0, &split_times, 4.0));
  split_sim.Run(10.0);
  split_sim.Run(20.0);

  Simulator single_sim;
  std::vector<double> single_times;
  single_sim.Schedule(
      std::make_shared<RecurringEvent>(4.0, &single_times, 4.0));
  single_sim.Run(20.0);

  REQUIRE(split_times == single_times);
  REQUIRE(split_sim.Now() == single_sim.Now());
}

// Test that an event at exactly the time limit runs once, not again later
TEST_CASE("Simulator event at time limit runs once", "[simulator]") {
  Simulator sim;
  double exec_time = -1.0;
  sim.Schedule(std::make_shared<TestEvent>(10.0, &exec_time));

  sim.Run(10.0);
  REQUIRE(exec_time == 10.0);  // Runs at the limit itself

  exec_time = -1.0;
  sim.Run(20.0);
  REQUIRE(exec_time == -1.0);  // Not executed a second time
}

// Test that a time limit before the current time is rejected
TEST_CASE("Simulator rejects time limit in the past", "[simulator]") {
  Simulator sim;
  double exec_time = -1.0;
  sim.Schedule(std::make_shared<TestEvent>(15.0, &exec_time));
  sim.Run(10.0);

  REQUIRE_THROWS_AS(sim.Run(5.0), std::invalid_argument);
  REQUIRE(sim.Now() == 10.0);  // Clock not moved backwards

  REQUIRE_NOTHROW(sim.Run(10.0));  // A limit equal to Now() is allowed
  REQUIRE_NOTHROW(sim.Run());      // Unlimited is always allowed
  REQUIRE(exec_time == 15.0);      // The pending event was not lost
}

// Test event cancellation
TEST_CASE("Simulator cancel event", "[simulator]") {
  Simulator sim;
  double exec_time = -1.0;

  auto event = std::make_shared<TestEvent>(5.0, &exec_time);
  sim.Schedule(event);
  event->Cancel();

  sim.Run();

  REQUIRE(exec_time == -1.0);  // Event should not execute
}

// The simulator sets an event's execution time when it is scheduled
TEST_CASE("Event fields are readable", "[simulator]") {
  Simulator sim;
  double exec_time = -1.0;
  auto first = std::make_shared<TestEvent>(4.0, &exec_time);
  sim.Schedule(first);
  sim.Run();

  auto second = std::make_shared<TestEvent>(2.5, &exec_time);
  REQUIRE(second->Delay() == 2.5);
  REQUIRE(second->Time() == 0.0);
  REQUIRE_FALSE(second->IsCancelled());

  sim.Schedule(second);
  REQUIRE(second->Time() == 6.5);

  second->Cancel();
  REQUIRE(second->IsCancelled());
}

// Runs the simulation and returns what it printed to std::cout
std::string CaptureRun(Simulator& sim) {
  std::ostringstream output;
  std::streambuf* original = std::cout.rdbuf(output.rdbuf());
  sim.Run();
  std::cout.rdbuf(original);
  return output.str();
}

// With logging on, the simulator prints each event's time and ToString(),
// which is "Event()" unless the event type overrides it
TEST_CASE("Simulator logs events", "[simulator]") {
  Simulator sim(true);
  double exec_time = -1.0;
  sim.Schedule(std::make_shared<TestEvent>(4.0, &exec_time));

  REQUIRE(CaptureRun(sim) == "t=   4.00 | Event()\n");
}

// The number of decimals in the log can be changed; the time column grows
// with it, so times below 10000 stay aligned
TEST_CASE("Simulator logs times with time_decimals", "[simulator]") {
  Simulator sim(true);
  double exec_time = -1.0;
  sim.Schedule(std::make_shared<TestEvent>(1.0624, &exec_time));
  sim.Schedule(std::make_shared<TestEvent>(1234.5, &exec_time));

  SECTION("three decimals") {
    sim.time_decimals = 3;
    REQUIRE(CaptureRun(sim) ==
            "t=   1.062 | Event()\n"
            "t=1234.500 | Event()\n");
  }

  SECTION("no decimals") {
    sim.time_decimals = 0;
    REQUIRE(CaptureRun(sim) ==
            "t=   1 | Event()\n"
            "t=1234 | Event()\n");
  }
}

// Logging must not change how the user's own output to std::cout looks
TEST_CASE("Simulator log leaves std::cout format unchanged", "[simulator]") {
  const std::ios::fmtflags flags_before = std::cout.flags();
  const std::streamsize precision_before = std::cout.precision();

  Simulator sim(true);
  double exec_time = -1.0;
  sim.Schedule(std::make_shared<TestEvent>(4.0, &exec_time));
  CaptureRun(sim);

  REQUIRE(std::cout.flags() == flags_before);
  REQUIRE(std::cout.precision() == precision_before);
}

// Test chained event scheduling
TEST_CASE("Simulator chained events", "[simulator]") {
  Simulator sim;
  int counter = 0;

  sim.Schedule(std::make_shared<ChainEvent>(1.0, &counter, 5));
  sim.Run();

  REQUIRE(counter == 5);
  REQUIRE(sim.Now() == 5.0);
}

// Test empty simulator
TEST_CASE("Simulator empty run", "[simulator]") {
  Simulator sim;
  sim.Run();  // Should not crash
  REQUIRE(sim.Now() == 0.0);
}

// Test run with no time limit (until queue empty)
TEST_CASE("Simulator run until empty", "[simulator]") {
  Simulator sim;
  double exec_time = -1.0;

  sim.Schedule(std::make_shared<TestEvent>(100.0, &exec_time));
  sim.Run(-1.0);  // Negative means no limit

  REQUIRE(exec_time == 100.0);
  REQUIRE(sim.Now() == 100.0);
}

// An empty event list gets a line of its own
TEST_CASE("PrintEventList of an empty event list", "[simulator]") {
  Simulator sim;
  std::ostringstream out;
  sim.PrintEventList(out);

  REQUIRE(out.str() ==
          "Event list at t=0.00:\n"
          "  (empty)\n");
}

// Printed in execution order: by time, and by scheduling order for equal
// times
TEST_CASE("PrintEventList prints events in execution order", "[simulator]") {
  Simulator sim;
  std::vector<std::string> executed;
  sim.Schedule(std::make_shared<NamedEvent>(3.0, "B", &executed));
  sim.Schedule(std::make_shared<NamedEvent>(1.25, "A", &executed));
  sim.Schedule(std::make_shared<NamedEvent>(3.0, "C", &executed));

  std::ostringstream out;
  sim.PrintEventList(out);

  REQUIRE(out.str() ==
          "Event list at t=0.00:\n"
          "  t=   1.25 | A\n"
          "  t=   3.00 | B\n"
          "  t=   3.00 | C\n");
}

// A cancelled event stays in the event list until its time, so it is printed
// with a mark
TEST_CASE("PrintEventList marks cancelled events", "[simulator]") {
  Simulator sim;
  std::vector<std::string> executed;
  sim.Schedule(std::make_shared<NamedEvent>(2.0, "A", &executed));
  auto end = std::make_shared<NamedEvent>(5.0, "End", &executed);
  sim.Schedule(end);
  end->Cancel();

  std::ostringstream out;
  sim.PrintEventList(out);

  REQUIRE(out.str() ==
          "Event list at t=0.00:\n"
          "  t=   2.00 | A\n"
          "  t=   5.00 | End (cancelled)\n");
}

// After Run(until), the list shows the current time and the events still
// waiting
TEST_CASE("PrintEventList after a run with a time limit", "[simulator]") {
  Simulator sim;
  std::vector<std::string> executed;
  sim.Schedule(std::make_shared<NamedEvent>(1.0, "A", &executed));
  sim.Schedule(std::make_shared<NamedEvent>(4.0, "B", &executed));
  sim.Run(2.5);

  std::ostringstream out;
  sim.PrintEventList(out);

  REQUIRE(out.str() ==
          "Event list at t=2.50:\n"
          "  t=   4.00 | B\n");
}

// The list uses time_decimals, like the event log
TEST_CASE("PrintEventList prints times with time_decimals", "[simulator]") {
  Simulator sim;
  std::vector<std::string> executed;
  sim.Schedule(std::make_shared<NamedEvent>(1.0624, "A", &executed));
  std::ostringstream out;

  SECTION("three decimals") {
    sim.time_decimals = 3;
    sim.PrintEventList(out);
    REQUIRE(out.str() ==
            "Event list at t=0.000:\n"
            "  t=   1.062 | A\n");
  }

  SECTION("no decimals") {
    sim.time_decimals = 0;
    sim.PrintEventList(out);
    REQUIRE(out.str() ==
            "Event list at t=0:\n"
            "  t=   1 | A\n");
  }
}

// Times of 10000 and more do not fit the usual width, so every time is padded
// to the longest one
TEST_CASE("PrintEventList lines up large times", "[simulator]") {
  Simulator sim;
  std::vector<std::string> executed;
  sim.Schedule(std::make_shared<NamedEvent>(2.0, "A", &executed));
  sim.Schedule(std::make_shared<NamedEvent>(123456.0, "B", &executed));

  std::ostringstream out;
  sim.PrintEventList(out);

  REQUIRE(out.str() ==
          "Event list at t=0.00:\n"
          "  t=     2.00 | A\n"
          "  t=123456.00 | B\n");
}

// Printing works on a copy: the events, including a cancelled one, are still
// there afterwards and run as before
TEST_CASE("PrintEventList leaves the event list unchanged", "[simulator]") {
  Simulator sim;
  std::vector<std::string> executed;
  sim.Schedule(std::make_shared<NamedEvent>(1.0, "A", &executed));
  auto cancelled = std::make_shared<NamedEvent>(2.0, "X", &executed);
  sim.Schedule(cancelled);
  cancelled->Cancel();
  sim.Schedule(std::make_shared<NamedEvent>(3.0, "B", &executed));

  std::ostringstream first;
  std::ostringstream second;
  sim.PrintEventList(first);
  sim.PrintEventList(second);
  REQUIRE(first.str() == second.str());

  sim.Run();
  REQUIRE(executed == std::vector<std::string>{"A", "B"});
  REQUIRE(sim.Now() == 3.0);
}

// Without a stream argument, PrintEventList prints to std::cout and leaves
// its format unchanged
TEST_CASE("PrintEventList prints to std::cout by default", "[simulator]") {
  const std::ios::fmtflags flags_before = std::cout.flags();
  const std::streamsize precision_before = std::cout.precision();
  Simulator sim;

  std::ostringstream output;
  std::streambuf* original = std::cout.rdbuf(output.rdbuf());
  sim.PrintEventList();
  std::cout.rdbuf(original);

  REQUIRE(output.str() ==
          "Event list at t=0.00:\n"
          "  (empty)\n");
  REQUIRE(std::cout.flags() == flags_before);
  REQUIRE(std::cout.precision() == precision_before);
}
