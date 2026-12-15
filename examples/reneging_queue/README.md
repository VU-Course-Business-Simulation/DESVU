# M/M/1 Queue with Reneging Example

An M/M/1 queue in which waiting customers are impatient: a customer who has waited longer than their patience leaves the queue without being served. This is called reneging, like a caller who hangs up in a call centre. The example shows how to schedule an event that may never happen, and how to cancel it. Read the [`simple_queue`](../simple_queue/) example first: this one uses the same structure.

## File Structure

```
reneging_queue/
├── CMakeLists.txt          # Build configuration
├── README.md               # This file
└── src/
    ├── main.cpp                # Main entry point, runs multiple replications
    ├── simulation_config.h     # Configuration parameters and RNG management
    ├── customer.h              # Customer data, including the scheduled abandonment
    ├── server.h                # Server class declaration
    ├── server.cpp              # Server class implementation
    ├── events.h                # Event class declarations
    └── events.cpp              # Event class implementations
```

## How Cancellation Works

1. A customer who arrives at a busy server joins the queue. At that moment the server draws the customer's patience and schedules an `AbandonmentEvent` at that delay. The customer keeps a `shared_ptr` to this event.
2. If service starts first, the server calls `Cancel()` on that event. The event stays in the simulator's queue, but its `Action()` is skipped when its time comes.
3. If the patience runs out first, the `AbandonmentEvent` runs and the server removes the customer from the queue.

A customer who finds the server idle is served immediately and gets no abandonment event.

## Architecture

The components are the same as in `simple_queue`, with these differences:

1. **simulation_config.h** has a patience rate (θ) and a separate random number stream for patience times.
2. **customer.h** has a number to identify the customer and the scheduled abandonment.
3. **Server** (server.h/cpp) keeps the queue in a `std::deque`, so a customer can be removed from the middle, and has `HandleAbandonment()`.
4. **Events** (events.h/cpp) add the **AbandonmentEvent**, which delegates to the Server.

## Statistics

- **Waiting Time**: waiting time of customers who are served
- **Abandoned**: 1 for a customer who leaves and 0 for a customer who is served, so its average is the fraction of customers who leave
- **Queue Length** and **Server Utilization**: time-weighted, as in `simple_queue`

`main.cpp` compares the mean queue length and the fraction of customers who leave with theoretical values. The model is a birth-death process (with n customers, the number goes down at rate μ + (n - 1)θ), so these follow from its stationary distribution.

## Building

From the project root:
```bash
cmake --build cmake-build-debug
```

The executable will be created at:
```
cmake-build-debug/examples/reneging_queue/reneging_queue.exe  # Windows
cmake-build-debug/examples/reneging_queue/reneging_queue      # Linux/Mac
```

## Running

```bash
cd cmake-build-debug/examples/reneging_queue
./reneging_queue.exe  # Windows
./reneging_queue      # Linux/Mac
```

## Analyzing the Results

Besides printing a report, the program writes `results.csv` to its working directory and prints the full path. It contains one row per replication and one column per statistic (`Fraction Abandoned`, `Mean Queue Length`, `Mean Waiting Time`).

## Things to Try

1. **Remove the cancellation**: comment out the `Cancel()` call in `Server::HandleServiceCompletion()` and run a Debug build. The `assert` in `Server::HandleAbandonment()` fails, because a customer who is already being served still tries to leave the queue
2. **Overloaded system**: set the arrival rate above the service rate. Without reneging the queue grows without bound; with reneging it stays finite
3. **Patience**: make customers more or less patient and see how the fraction that leaves and the waiting time of served customers change
4. **Event log**: run one replication with `verbose = true` and follow a customer from arrival to service or abandonment

## Learning Objectives

This example demonstrates:
- ✅ Scheduling an event that may never happen
- ✅ Cancelling an event with `Cancel()`
- ✅ Removing a customer from the middle of a queue
- ✅ Comparison with theoretical results
