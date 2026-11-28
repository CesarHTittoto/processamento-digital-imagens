cmake_minimum_required(VERSION 3.10)
project(Capitulo16_DFT)

find_package(OpenCV REQUIRED)
include_directories(${OpenCV_INCLUDE_DIRS})

add_executable(dft dft.cpp)
target_link_libraries(dft ${OpenCV_LIBS})

add_executable(dft_yml dft_yml.cpp)
target_link_libraries(dft_yml ${OpenCV_LIBS})