cmake_minimum_required(VERSION 3.14)
project(SmartParking CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Threads REQUIRED)

# Everything except main.cpp is the system itself (models, managers,
# controllers, views, storage). The program and the tests both link it.
file(GLOB SYSTEM_SOURCES CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/src/*.cpp)
list(FILTER SYSTEM_SOURCES EXCLUDE REGEX ".*/main\\.cpp$")

add_library(smartparking_core STATIC ${SYSTEM_SOURCES})
target_include_directories(smartparking_core PUBLIC ${CMAKE_SOURCE_DIR}/src ${CMAKE_SOURCE_DIR}/third_party/json)
target_compile_definitions(smartparking_core PRIVATE SMARTPARKING_SOURCE_DIR="${CMAKE_SOURCE_DIR}")

add_executable(SmartParking src/main.cpp)
target_link_libraries(SmartParking PRIVATE smartparking_core Threads::Threads)

# ---------------------------------------------------------------- tests
# GoogleTest is downloaded automatically the first time you configure
# (internet needed once). Build and run:
#   cmake -S . -B build && cmake --build build && ctest --test-dir build --output-on-failure
enable_testing()

include(FetchContent)
FetchContent_Declare(googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

add_executable(smartparking_tests
    tests/AcceptanceTests.cpp
    tests/WorkflowTests.cpp
    tests/StaffManagerTests.cpp
    tests/PersistenceTests.cpp
    tests/QrSignatureTests.cpp
    tests/ValidationTests.cpp)
target_link_libraries(smartparking_tests PRIVATE smartparking_core GTest::gtest_main Threads::Threads)

include(GoogleTest)
gtest_discover_tests(smartparking_tests)
