# DESVU Examples

Each example is a complete simulation that you can build and run. All examples use the same file structure, so once you know one, the others read the same way.

| Example | Model | What it shows | Level |
|---|---|---|---|
| [`simple_queue`](simple_queue/) | M/M/1 queue | Scheduling events, event-based and time-weighted statistics, replications, CSV export | Beginner |
| [`reneging_queue`](reneging_queue/) | M/M/1 queue with impatient customers | Cancelling events | Intermediate |

## Structure

Every example has a `README.md`, a `CMakeLists.txt` and a `src/` folder with:

- `simulation_config.h`: parameters, random number generators and distributions
- `customer.h`: the customer data
- `server.h` / `server.cpp`: the queue and the logic of the system
- `events.h` / `events.cpp`: the events, which pass the work on to the server
- `main.cpp`: runs the replications and prints the results

The code follows the design rule in the [main README](../README.md#design-rule).

## Building and Running

The examples are built together with the library (CMake option `DESVU_BUILD_EXAMPLES`, on by default). From the project root:

```bash
cmake -S . -B build
cmake --build build
```

Each example ends up in its own folder, for example:

```bash
./build/examples/simple_queue/simple_queue        # Linux/Mac
build\examples\simple_queue\simple_queue.exe      # Windows
```

## Adding an Example

1. Create a folder `examples/my_example/` with the structure above and a `CMakeLists.txt` like the one in `simple_queue/`.
2. Add `add_desvu_subdirectory_example(my_example)` to `examples/CMakeLists.txt`.
3. Add a row to the table above and to the examples table in the [main README](../README.md).
