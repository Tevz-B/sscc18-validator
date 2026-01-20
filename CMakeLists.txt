cmake_minimum_required(VERSION 3.10)

project(sscc18validator)

# C++ standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

add_subdirectory(validator)
add_subdirectory(app)
add_subdirectory(test)

