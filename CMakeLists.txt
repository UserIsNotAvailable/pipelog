cmake_minimum_required(VERSION 3.28)
project(pipelog C)
set(CMAKE_C_STANDARD 23)

add_subdirectory(common)
add_subdirectory(logger)
add_subdirectory(aggregator)
add_subdirectory(filter)

add_executable(main main.c)
target_link_libraries(main PRIVATE common)
add_dependencies(main logger aggregator filter)