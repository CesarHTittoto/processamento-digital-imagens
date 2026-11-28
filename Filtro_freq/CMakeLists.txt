cmake_minimum_required(VERSION 3.10)
project(Capitulo17_Homomorphic)

find_package(OpenCV REQUIRED)
include_directories(${OpenCV_INCLUDE_DIRS})

add_executable(dftfilter dftfilter.cpp)
target_link_libraries(dftfilter ${OpenCV_LIBS})