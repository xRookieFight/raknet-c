add_executable(server_example server_example.c)
add_executable(client_example client_example.c)
add_executable(ping_example ping_example.c)

if(WIN32)
    target_link_libraries(server_example PRIVATE raknet ws2_32)
    target_link_libraries(client_example PRIVATE raknet ws2_32)
    target_link_libraries(ping_example PRIVATE raknet ws2_32)
else()
    target_link_libraries(server_example PRIVATE raknet Threads::Threads)
    target_link_libraries(client_example PRIVATE raknet Threads::Threads)
    target_link_libraries(ping_example PRIVATE raknet Threads::Threads)
endif()

set_target_properties(server_example client_example ping_example PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)
