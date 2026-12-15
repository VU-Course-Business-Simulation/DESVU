# M/M/1 Queue with Reneging (Impatient Customers) Example

add_executable(reneging_queue
    src/main.cpp
    src/events.cpp
    src/server.cpp
)

target_include_directories(reneging_queue PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(reneging_queue PRIVATE desvu)

