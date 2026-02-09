enable_testing()

add_executable(test_queue test_queue.c)
target_link_libraries(test_queue PRIVATE raknet Threads::Threads)

add_executable(test_connection test_connection.c)
target_link_libraries(test_connection PRIVATE raknet Threads::Threads)

set_target_properties(test_queue test_connection PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/tests"
)

add_test(NAME QueueTest COMMAND test_queue)
add_test(NAME ConnectionTest COMMAND test_connection)
