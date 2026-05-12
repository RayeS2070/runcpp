cmake_minimum_required(VERSION 4.2.0)
project(runcpp LANGUAGES CXX C)

set(CMAKE_CXX_STANDARD 26)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)

include(cmake/CPM.cmake)
include(cmake/sanitize.cmake)

CPMAddPackage("gh:fmtlib/fmt#12.1.0")
# CPMAddPackage("gh:eliaskosunen/scnlib#v4.0.1")
CPMAddPackage("gh:skypjack/entt#v3.16.0")
CPMAddPackage(
        URI "gh:gabime/spdlog#v1.16.0"
        OPTIONS "SPDLOG_BUILD_WARNINGS ON" "SPDLOG_NO_TLS ON"
)
CPMAddPackage(
        URI "gh:boostorg/boost#boost-1.91.0"
        OPTIONS "BOOST_ENABLE_CMAKE ON")
CPMAddPackage("gh:NVIDIA/stdexec#nvhpc-25.09")
CPMAddPackage("gh:kelbon/kelcoro#v1.4.2")
# CPMAddPackage("gh:llvm/llvm-project#llvmorg-22.1.3")

find_package(Qt6 REQUIRED COMPONENTS Core Widgets)

find_package(TBB REQUIRED)

# find_package(Clang CONFIG REQUIRED)
# find_package(LLVM CONFIG REQUIRED)

if (TARGET Qt6::Core)
        qt_add_executable(${CMAKE_PROJECT_NAME})
else()
        add_executable(${CMAKE_PROJECT_NAME})
endif()

add_subdirectory(ext)

# add_subdirectory(src/tasks)

set(AA_ENABLE_TESTING OFF)
add_subdirectory(third_party/AnyAny)

target_sources(
        ${CMAKE_PROJECT_NAME}
        PRIVATE
        src/main.cpp
)

target_link_libraries(${CMAKE_PROJECT_NAME}
        PUBLIC
        ext
        anyanylib
)

# target_link_libraries(${CMAKE_PROJECT_NAME} PRIVATE fibonacci)

# add_subdirectory(tests)
# add_subdirectory(benchmarks)

target_compile_options(${CMAKE_PROJECT_NAME} PUBLIC
        -Wall
        -Wextra
        -pedantic
)

target_compile_options(${CMAKE_PROJECT_NAME} PUBLIC -fno-omit-frame-pointer)
target_link_options(${CMAKE_PROJECT_NAME} PUBLIC -Wall -Wextra -pedantic)

target_compile_definitions(${CMAKE_PROJECT_NAME} PUBLIC
        BOOST_STACKTRACE_USE_ADDR2LINE
)
target_link_libraries(${CMAKE_PROJECT_NAME} PRIVATE
        fmt::fmt
        # scn::scn
        spdlog::spdlog
        EnTT::EnTT
        STDEXEC::stdexec
        kelcorolib
        Boost::headers
        Boost::locale
        Boost::stacktrace_backtrace
        boost_stacktrace_from_exception
        Boost::fiber
        Boost::context
        Boost::system
        # Qt6::Core
        # Qt6::Widgets
)

target_link_libraries(${CMAKE_PROJECT_NAME} PRIVATE TBB::tbb)

target_link_libraries(${CMAKE_PROJECT_NAME} PUBLIC stdc++exp)

sanitize(${CMAKE_PROJECT_NAME} "addr,ub")
