project(cpprun_tests)

find_package(GTest CONFIG REQUIRED)

add_executable(${PROJECT_NAME}
        main.cpp
        max_subsequence/max_subsequence.cpp
        manacher/manacher.cpp
        smallestklen/smallestklen.cpp
        poland_ext/poland_ext.cpp
)

target_link_libraries(${PROJECT_NAME} PRIVATE GTest::gtest GTest::gmock)

target_link_libraries(${PROJECT_NAME} PRIVATE max_subsequence)
# target_link_libraries(${PROJECT_NAME} PRIVATE fibonacci)
target_link_libraries(${PROJECT_NAME} PRIVATE manacher)
target_link_libraries(${PROJECT_NAME} PRIVATE smallestklen)
target_link_libraries(${PROJECT_NAME} PRIVATE poland_ext)

add_test(NAME ctests COMMAND ${PROJECT_NAME})

sanitize(${PROJECT_NAME} "addr,ub")
