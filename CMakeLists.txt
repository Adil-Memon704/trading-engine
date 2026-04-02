cmake_minimum_required(VERSION 3.16)
project(TradingEngine LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ── Include dirs ─────────────────────────────────────────────
include_directories(include)

# ── Shared library of engine logic ───────────────────────────
add_library(engine_lib
    src/OrderBook.cpp
    src/PositionEngine.cpp
)
target_include_directories(engine_lib PUBLIC include)

# ── Main executable ──────────────────────────────────────────
add_executable(trading_engine src/main.cpp)
target_link_libraries(trading_engine PRIVATE engine_lib)

# On Unix, link pthreads (needed by CommandQueue).
find_package(Threads REQUIRED)
target_link_libraries(trading_engine PRIVATE Threads::Threads)

# ── Unit tests ───────────────────────────────────────────────
add_executable(run_tests tests/test_main.cpp)
target_include_directories(run_tests PRIVATE include tests)
target_link_libraries(run_tests PRIVATE engine_lib)

enable_testing()
add_test(NAME UnitTests COMMAND run_tests)
