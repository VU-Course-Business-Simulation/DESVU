<p align="center">
  <img src="docs/images/desvu-logo.png" alt="DESVU: discrete-event simulation in C++" width="480">
</p>

# DESVU - Discrete Event Simulation Library

[![CI](https://github.com/VU-Course-Business-Simulation/DESVU/actions/workflows/ci.yml/badge.svg)](https://github.com/VU-Course-Business-Simulation/DESVU/actions/workflows/ci.yml)
[![codecov](https://codecov.io/gh/VU-Course-Business-Simulation/DESVU/branch/main/graph/badge.svg)](https://codecov.io/gh/VU-Course-Business-Simulation/DESVU)
![C++17](https://img.shields.io/badge/C%2B%2B-17-blue.svg)
![Header-Only](https://img.shields.io/badge/header--only-yes-green.svg)
![License](https://img.shields.io/badge/license-MIT-blue.svg)

A lightweight, educational discrete event simulation (DES) library designed for teaching simulation concepts at Vrije Universiteit Amsterdam (VU).

## Features

DESVU is header-only, so you include `<desvu/desvu.h>` and there is nothing to build or link. A simulator runs your events in order of time, and statistics classes record event-based observations (such as waiting times) and time-weighted values (such as queue lengths). It uses only standard C++17. The examples are complete simulations with explanations, and the unit tests run on Linux and Windows for every change.

---

## Table of Contents

- [Quick Start](#quick-start)
- [Core Concepts](#core-concepts)
- [Quick Reference](#quick-reference)
- [API Reference](#api-reference)
- [Project Structure](#project-structure)
- [Installation](#installation)
- [Building and Testing](#building-and-testing)
- [Contributing](#contributing)
- [Requirements](#requirements)
- [License](#license)

---

## Quick Start

Here's a simple discrete event simulation that prints a message:

```cpp
#include <desvu/desvu.h>
#include <iostream>
#include <memory>

class PrintEvent : public desvu::Event {
public:
    explicit PrintEvent(double delay) : Event(delay) {}
    
    void Action(desvu::Simulator& sim) override {
        std::cout << "Event executed at time " << sim.Now() << "\n";
    }
};

int main() {
    desvu::Simulator sim;
    auto event = std::make_shared<PrintEvent>(5.0);
    sim.Schedule(event);
    sim.Run(10.0);
    return 0;
}
```

**Output:**
```
Event executed at time 5
```

Complete examples are in [`examples/`](examples/):

| Example | Model | What it shows | Level |
|---|---|---|---|
| [`simple_queue`](examples/simple_queue/) | M/M/1 queue | Scheduling events, event-based and time-weighted statistics, replications, CSV export | Beginner |
| [`reneging_queue`](examples/reneging_queue/) | M/M/1 queue with impatient customers | Cancelling events | Intermediate |

---

## Core Concepts

### Events

Events represent actions at specific simulation times. Create custom events by inheriting from `desvu::Event`:

```cpp
class MyEvent : public desvu::Event {
public:
    explicit MyEvent(double delay) : Event(delay) {}
    
    void Action(desvu::Simulator& sim) override {
        // Your event logic here. It can schedule
        // new events using sim.Schedule(new_event)
    }
};
```

When one event's `Action()` schedules another event type, that other event class must be declared before it is used. A common pattern is to put the class declaration in a header file (e.g., `my_event.h`) and its method definitions in a source file (e.g., `my_event.cpp`). Then other events can `#include "my_event.h"` and safely schedule `MyEvent` instances inside their own `Action()` methods.

### Simulator

The simulator manages time and executes events in chronological order:

- `sim.Now()` - Get current simulation time
- `sim.Schedule(event)` - Schedule an event for future execution
- `sim.Run(until)` - Run the simulation up to time `until` (or until no events are left)
- `sim.PrintEventList()` - Print the events that are waiting to be executed

### Logging a discrete event simulation

While developing or debugging a model, it helps to see which events run at which times. Construct the `Simulator` with `log_events = true` (default is `false`) and it prints the time and `ToString()` of every event it runs (cancelled events are skipped). Override `ToString()` for your own message:

```cpp
#include <desvu/desvu.h>
#include <iostream>
#include <memory>

class PrintEvent : public desvu::Event {
public:
    explicit PrintEvent(double delay) : Event(delay) {}

    void Action(desvu::Simulator& /*sim*/) override {}  // Does nothing

    std::string ToString() const override { return "This is PrintEvent!"; }
};

int main() {
    desvu::Simulator sim(true);  // log_events = true
    sim.Schedule(std::make_shared<PrintEvent>(5.0));
    sim.Run(10.0);
    return 0;
}
```

**Output:**
```
t=   5.00 | This is PrintEvent!
```

Times are printed with 2 decimals. Set `time_decimals` to change that, for example `sim.time_decimals = 3;` before `sim.Run()`. The log does not change the format of your own output to `std::cout`.

The log shows the events that have run. To see the events that are still waiting, call `PrintEventList()`. It prints the event list in the order the events will run, and marks cancelled events, which stay in the list until their time. You can call it at any moment, for example before `Run()`, between two `Run(until)` calls, or inside an event's `Action()`. With `PrintEvent` from above:

```cpp
desvu::Simulator sim;
sim.Schedule(std::make_shared<PrintEvent>(5.0));
auto late = std::make_shared<PrintEvent>(12.5);
sim.Schedule(late);
sim.Schedule(std::make_shared<PrintEvent>(20.0));
late->Cancel();
sim.Run(10.0);
sim.PrintEventList();
```

**Output:**
```
Event list at t=10.00:
  t=  12.50 | This is PrintEvent! (cancelled)
  t=  20.00 | This is PrintEvent!
```

### Statistics

#### Event-Based Statistics
For measurements taken at specific events (e.g., waiting times, service times):

```cpp
desvu::EventStats waiting_times("Waiting Time");
waiting_times.Add(5.2);
waiting_times.Add(3.8);
waiting_times.Add(4.5);
waiting_times.Add(6.1);
std::cout << "Average: " << waiting_times.Average() << "\n";

// Compute 95% confidence interval for the mean
auto [lower, upper] = waiting_times.ConfidenceInterval95();
std::cout << "95% CI: [" << lower << ", " << upper << "]\n";
```

#### Time-Weighted Statistics
For state variables that persist over time (e.g., queue length, server utilization):

```cpp
desvu::TimeWeightedStats queue_length("Queue Length");
queue_length.Update(0.0, 0);   // 0 customers at time 0
queue_length.Update(1.5, 1);   // 1 customer at time 1.5
queue_length.Update(3.2, 0);   // 0 customers at time 3.2
std::cout << "Average: " << queue_length.Average(10.0) << "\n";
```

#### Stats Collector
Manage multiple statistics with a unified interface:

```cpp
desvu::StatsCollector stats;
stats.Add("Waiting Time", 5.2);              // Event-based
stats.Update("Queue Length", sim.Now(), 3);   // Time-weighted
std::cout << stats.Report(sim.Now()) << "\n";
```

The `StatsCollector` automatically creates statistics on first use:
- Calling `stats.Add("Waiting Time", 5.2);` creates (if needed) or reuses an `EventStats` named `"Waiting Time"` and records the new observation.
- Calling `stats.Update("Queue Length", sim.Now(), 3);` creates (if needed) or reuses a `TimeWeightedStats` named `"Queue Length"` and updates it with the new time/value pair.

#### Exporting to CSV
Write all event-based observations to a CSV file, e.g. to analyze replications in Excel or Python:

```cpp
std::ofstream file("results.csv");  // #include <fstream>
stats.WriteCsv(file);
```

Each statistic becomes a column (sorted by name) and each observation a row. Time-weighted statistics are not included.

---

## Quick Reference

### Common Patterns

#### Scheduling Events
```cpp
// Schedule directly
sim.Schedule(std::make_shared<MyEvent>(delay));

// Keep the pointer if you may want to cancel the event later
auto event = std::make_shared<MyEvent>(delay);
sim.Schedule(event);
event->Cancel();  // Its Action() will not be executed
```

#### Managing Queues
```cpp
std::queue<Customer> waiting_queue;

waiting_queue.push(customer);    // Add
Customer next = waiting_queue.front();
waiting_queue.pop();              // Remove
if (waiting_queue.empty()) { }   // Check
std::size_t length = waiting_queue.size();
```

#### Random Number Generation
```cpp
std::mt19937 rng(42);  // Seed for reproducibility
std::exponential_distribution<> exp_dist(rate);
std::uniform_real_distribution<> unif_dist(min, max);
std::normal_distribution<> norm_dist(mean, std_dev);

double value = exp_dist(rng);
```

#### Statistics Collection Patterns
```cpp
// Queue length (time-weighted)
stats.Update("Queue Length", sim.Now(), queue.size());

// Server utilization (time-weighted)
stats.Update("Utilization", sim.Now(), server_busy ? 1.0 : 0.0);

// Waiting time (event-based)
stats.Add("Waiting Time", sim.Now() - arrival_time);
```

---

## API Reference

### `desvu::Event`
Abstract base class for simulation events.

- **Constructor**: `Event(double delay)` - Create event with specified delay
- **Virtual method**: `void Action(Simulator& sim)` - Implement event behavior
- **Method**: `void Cancel()` - Mark event as cancelled so its Action will not be executed when the simulator processes it (it remains queued internally)
- **Method**: `double Delay() const` - Delay from scheduling to execution
- **Method**: `double Time() const` - Absolute execution time, set by `Simulator::Schedule` (0 before that)
- **Method**: `bool IsCancelled() const` - Whether `Cancel()` was called
- **Virtual method**: `std::string ToString() const` - Returns a textual description of the event; override this in your own event types to provide meaningful log messages, which are printed when the `Simulator` is constructed with `log_events = true` and by `Simulator::PrintEventList`.

### `desvu::Simulator`
Discrete event simulation engine.

- **Constructor**: `Simulator(bool log_events = false)` - When `log_events = true` the DES log is printed.
- **Member**: `int time_decimals = 2` - Number of decimals of the times in the DES log and in `PrintEventList`.
- **Method**: `double Now() const` - Get current simulation time
- **Method**: `void Schedule(std::shared_ptr<Event> event)` - Schedule an event
- **Method**: `void Run(double until = -1.0)` - Run the simulation up to and including time `until` (or until no events are left if unlimited); the clock ends at `until` (or at the last event). Later events stay queued, so a next `Run` continues. Throws `std::invalid_argument` if `until` is earlier than `Now()`.
- **Method**: `void PrintEventList(std::ostream& out = std::cout) const` - Print the events waiting to be executed, in execution order; cancelled events are marked and times are padded to the longest one. The simulation is not changed.

### `desvu::EventStats`
Statistics for event-based observations (recorded at specific events).

- **Constructor**: `EventStats(const std::string& name)`
- **Method**: `void Add(double value)` - Add observation
- **Method**: `double Average() const` - Compute mean
- **Method**: `double StandardDeviation() const` - Compute sample standard deviation
- **Method**: `double Min() const` / `double Max() const` - Get extremes
- **Method**: `std::size_t Count() const` - Get number of observations
- **Method**: `std::pair<double, double> ConfidenceInterval95() const` - Compute 95% confidence interval; throws `std::invalid_argument` with fewer than 2 observations
- **Method**: `const std::vector<double>& Observations() const` - Get all observations
- **Method**: `const std::string& Name() const` - Get name
- **Method**: `std::string Report() const` - Generate formatted report with `name`

### `desvu::TimeWeightedStats`
Statistics for time-weighted values (initialized with value 0 at time 0).

- **Constructor**: `TimeWeightedStats(const std::string& name)`
- **Method**: `void Update(double time, double value)` - Update value at time; throws `std::invalid_argument` if `time` lies before the last update
- **Method**: `std::size_t Count() const` - Number of `Update` calls
- **Method**: `double Average(double end_time) const` - Compute time-weighted average up to `end_time`; throws `std::invalid_argument` if `end_time` lies before the last update
- **Method**: `double Min() const` / `double Max() const` - Get extremes
- **Method**: `double LastValue() const` / `double LastTime() const` - Get value and time of the last update
- **Method**: `double Integral() const` - Get area under the curve up to the last update
- **Method**: `const std::string& Name() const` - Get name
- **Method**: `std::string Report(double end_time) const` - Generate formatted report with `name`

### `desvu::StatsCollector`
Container for managing multiple statistics.

- **Method**: `void Add(const std::string& name, double value)` - Add event-based observation
- **Method**: `void Update(const std::string& name, double time, double value)` - Update time-weighted statistic to a new value
- **Method**: `const EventStats& GetEvent(const std::string& name) const` - Get event-based statistic; throws `std::out_of_range` if it does not exist
- **Method**: `const TimeWeightedStats& GetTimeWeighted(const std::string& name) const` - Get time-weighted statistic; throws `std::out_of_range` if it does not exist
- **Method**: `bool HasEvent(const std::string& name) const` / `bool HasTimeWeighted(const std::string& name) const` - Check whether a statistic exists
- **Method**: `std::vector<std::string> EventNames() const` / `std::vector<std::string> TimeWeightedNames() const` - Get all names
- **Method**: `std::string Report(double end_time) const` - Generate full report
- **Method**: `void WriteCsv(std::ostream& out) const` - Write all event-based observations as CSV: one column per statistic (sorted by name), one observation per row

---

## Project Structure

```
desvu/
├── CMakeLists.txt              # Root build configuration
├── README.md                   # This file
├── LICENSE                     # MIT License
├── .github/workflows/ci.yml    # Tests, coverage and formatting on every push
├── include/
│   └── desvu/
│       ├── desvu.h            # Main header (includes all)
│       ├── core/
│       │   ├── event.h        # Event base class
│       │   └── simulator.h    # Simulation engine
│       └── stats/
│           ├── event_stats.h           # Event-based statistics
│           ├── time_weighted_stats.h   # Time-weighted statistics
│           └── stats_collector.h       # Statistics container
├── tests/
│   ├── CMakeLists.txt
│   ├── test_simulator.cpp
│   ├── test_event_stats.cpp
│   ├── test_time_weighted_stats.cpp
│   └── test_stats_collector.cpp
└── examples/
    ├── CMakeLists.txt
    ├── README.md
    ├── simple_queue/           # M/M/1 queue example
    │   ├── CMakeLists.txt
    │   ├── README.md
    │   └── src/
    │       ├── main.cpp
    │       ├── simulation_config.h
    │       ├── customer.h
    │       ├── server.h
    │       ├── server.cpp
    │       ├── events.h
    │       └── events.cpp
    └── reneging_queue/         # M/M/1 queue with impatient customers
        ├── CMakeLists.txt
        ├── README.md
        └── src/                # Same files as simple_queue
```

---

## Installation

DESVU is automatically installed in the Business Simulation JetBrains Academy course. To use DESVU in your own CMake project, first create a normal CMake-based C++ project (with its own `CMakeLists.txt`), then choose one of the methods below and add its snippet to your project's `CMakeLists.txt`.

### Method 1: CMake FetchContent (Recommended)

This is also the method used to install DESVU in the Business Simulation JetBrains Academy course. In your top-level `CMakeLists.txt` (or wherever you configure dependencies):

```cmake
include(FetchContent)

# Only the library is needed, not DESVU's own tests and examples
set(DESVU_BUILD_TESTS OFF CACHE BOOL "Build DESVU tests" FORCE)
set(DESVU_BUILD_EXAMPLES OFF CACHE BOOL "Build DESVU examples" FORCE)

# The archive of a version tag; CMake downloads it itself, so git is not needed
FetchContent_Declare(
    desvu
    URL https://github.com/VU-Course-Business-Simulation/DESVU/archive/refs/tags/v2.1.0.zip
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(desvu)

add_executable(your_target your_main.cpp)
target_link_libraries(your_target PRIVATE desvu)
```

Change `v2.1.0` to another version from the [tags](https://github.com/VU-Course-Business-Simulation/DESVU/tags) to use that version. `DOWNLOAD_EXTRACT_TIMESTAMP` needs CMake 3.24 or later; leave it out on older versions.

### Method 2: Direct Include

If you prefer to vendor the headers directly, copy the `include/desvu/` directory from this repository into your project (for example under `external/desvu/`), then add the include path in your `CMakeLists.txt`:

```cmake
add_executable(your_target your_main.cpp)

target_include_directories(your_target PRIVATE path/to/include)
# Example: external/desvu/include
```

Use `#include <desvu/desvu.h>` (or individual headers under `desvu/core/` and `desvu/stats/`) from your own source files.

---

## Building and Testing

To build the tests and examples yourself, you need a C++17 compiler and CMake. Opening the folder in CLion also works.

### Clone and Build

```bash
git clone https://github.com/VU-Course-Business-Simulation/DESVU.git
cd DESVU
cmake -S . -B build
cmake --build build
```

To choose a specific generator, for example the MinGW toolchain that CLion installs on Windows, add `-G "MinGW Makefiles"` to the first `cmake` command.

### Running Tests

```bash
ctest --test-dir build --output-on-failure

# Or run one test program
./build/tests/test_simulator
```

### Running Examples

```bash
./build/examples/simple_queue/simple_queue        # Linux/Mac
build\examples\simple_queue\simple_queue.exe      # Windows
```

See [`examples/`](examples/) for all examples.

---

## Contributing

Contributions are welcome. DESVU is used for teaching, so clear code and documentation matter most.

### Guidelines

- Follow the [code style](#code-style) and the [design rule](#design-rule).
- Add Doxygen comments to every public class and function.
- Add Catch2 tests for new features.
- Keep the examples simple and explained.
- When you add or change a public function, update its Doxygen comment and its line in the [API Reference](#api-reference). The API Reference is also handed out with the exam, so it must list every public function with its current signature.

### Development Workflow

1. Fork the repository
2. Create a feature branch: `git checkout -b feature/your-feature-name`
3. Make your changes
4. Write tests and ensure they pass: `ctest --test-dir build`
5. Update documentation
6. Submit a pull request; CI runs the tests, checks coverage and checks the formatting

### Code Style

This project follows the [Google C++ Style Guide](https://google.github.io/styleguide/cppguide.html).

Quick reference:
- Files: `snake_case.h`
- Classes and functions: `PascalCase`
- Variables: `snake_case`, private members with a trailing underscore (`queue_`)
- Constants: `kPascalCase`

The `.clang-format` file holds the layout rules. Format your changes with clang-format 23.1.5 (`pipx install clang-format==23.1.5`), because CI rejects code that differs from it, and other versions differ in details:

```bash
git ls-files '*.cpp' '*.h' '*.hpp' | xargs clang-format -i --style=file
```

### Design Rule

Make members public by default, and private only when a wrong write would silently break the simulation, such as the simulation clock, the statistics, or a queue and its busy flag. Private members can only be changed through the class's own functions, and other code reads them through `const` getters. A configuration stays a public `struct`, but its parameters are `const`: its random distributions are built from them once, so changing a rate afterwards would silently have no effect. Objects that don't own what they use refer to it by reference; use a pointer only where a reference can't be used, such as when it may be null, may point to something else later, or is stored in a container. Use `std::shared_ptr` only for events, which both the simulator and your code hold.

### Testing

Use Catch2 framework:

```cpp
#include <desvu/desvu.h>
#include <catch2/catch_test_macros.hpp>

TEST_CASE("Description", "[category]") {
    desvu::Simulator sim;
    sim.Run(10.0);
    REQUIRE(sim.Now() == 10.0);
}
```

Examine existing tests in `tests/` for more examples.

---

## Requirements

- C++17 or later
- CMake 3.15 or later, for the tests and examples
- Catch2, which CMake fetches automatically for the tests

[CI](https://github.com/VU-Course-Business-Simulation/DESVU/actions/workflows/ci.yml) tests every change with the current GCC (Linux) and MSVC (Windows).

---

## License

MIT License - see [LICENSE](LICENSE) file for details.

---

## Authors

Created by Joost Berkhout, Assistant Professor at Vrije Universiteit Amsterdam, for teaching discrete event simulation.

---

## Acknowledgments

Inspired by the SSJ (Stochastic Simulation in Java) library, adapted for C++ education.
