project(async_service LANGUAGES CXX)

add_library(${PROJECT_NAME} OBJECT)

set(SOURCES
        include/service.hpp
        src/service.cpp
)

target_sources(${PROJECT_NAME} PRIVATE ${SOURCES})

target_link_libraries(${PROJECT_NAME}
        PRIVATE
        fmt::fmt
        Boost::headers
        spdlog::spdlog
)

target_include_directories(
        ${PROJECT_NAME}
        PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)
