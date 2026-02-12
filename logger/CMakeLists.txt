add_executable(logger logger.c)
target_link_libraries(logger PRIVATE common)
target_include_directories(logger PRIVATE ${CMAKE_SOURCE_DIR}/common)
