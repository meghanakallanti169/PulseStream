
cmake_minimum_required(VERSION 3.16)

project(PulseStream VERSION 1.0.0 LANGUAGES CXX)

# ---------------- C++ CONFIGURATION ----------------

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# ---------------- THREAD SUPPORT ----------------

find_package(Threads REQUIRED)

# ---------------- MAIN APPLICATION ----------------

add_executable(PulseStream
    src/main.cpp
)

target_include_directories(PulseStream PRIVATE include)

target_link_libraries(PulseStream PRIVATE Threads::Threads)


# ---------------- COMPILER OPTIMIZATION ----------------

if(MSVC)

    target_compile_options(PulseStream PRIVATE /O2 /W4)

else()

    target_compile_options(PulseStream PRIVATE
        -O3
        -Wall
        -Wextra
        -Wpedantic
    )

endif()


# ---------------- RING BUFFER UNIT TEST ----------------

enable_testing()

add_executable(ring_buffer_test
    tests/ring_buffer_test.cpp
)

target_include_directories(ring_buffer_test PRIVATE include)

target_link_libraries(ring_buffer_test PRIVATE Threads::Threads)

add_test(
    NAME RingBufferTest
    COMMAND ring_buffer_test
)


# ---------------- RING BUFFER STRESS TEST ----------------

add_executable(ring_buffer_stress_test
    tests/ring_buffer_stress_test.cpp
)

target_include_directories(ring_buffer_stress_test PRIVATE include)

target_link_libraries(ring_buffer_stress_test PRIVATE Threads::Threads)


# ---------------- BUILD COMPLETE ----------------

message(STATUS "PulseStream configuration completed")
