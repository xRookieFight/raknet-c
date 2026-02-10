cmake_minimum_required(VERSION 3.10)
project(raknet-c VERSION 1.0.0 LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -Wall -Wextra")
set(CMAKE_C_FLAGS_DEBUG "-g -O0")
set(CMAKE_C_FLAGS_RELEASE "-O2")

find_package(Threads REQUIRED)

include_directories(${PROJECT_SOURCE_DIR}/include)

set(RAKNET_SOURCES
        src/client.c
        src/queue/queue.c
        src/server.c
        src/utils/utils.c
        src/utils/advertisement.c
        src/packet/unconnected_ping.c
        src/packet/unconnected_pong.c
        src/packet/open_connection_request1.c
        src/packet/open_connection_reply1.c
        src/packet/open_connection_request2.c
        src/packet/open_connection_reply2.c
        src/handler/handler_unconnected_ping.c
        src/handler/handler_open_connection_request1.c
        src/handler/handler_open_connection_request2.c
)

add_library(raknet STATIC ${RAKNET_SOURCES})
target_link_libraries(raknet PRIVATE Threads::Threads)

set_target_properties(raknet PROPERTIES
    PUBLIC_HEADER "include/raknet.h"
    ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib"
)

option(BUILD_EXAMPLES "Build example programs" ON)

if(BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()

option(BUILD_TESTS "Build test programs" OFF)

if(BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

install(TARGETS raknet
    ARCHIVE DESTINATION lib
    PUBLIC_HEADER DESTINATION include
)

install(FILES include/raknet.h DESTINATION include)

set(CPACK_PROJECT_NAME ${PROJECT_NAME})
set(CPACK_PROJECT_VERSION ${PROJECT_VERSION})
include(CPack)
