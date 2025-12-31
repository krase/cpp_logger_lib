cmake_minimum_required(VERSION 4.0)
project(logger)

set(CMAKE_CXX_STANDARD 17)

add_library(logger SHARED src/library.cpp)




add_executable(try
    main.cpp
)

target_link_libraries(try
    PUBLIC logger
)
