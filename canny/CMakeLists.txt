cmake_minimum_required(VERSION 3.25.0)
project(canny VERSION 0.1.0 LANGUAGES C CXX)

find_package(OpenCV REQUIRED)
include_directories(${OpenCV_INCLUDE_DIRS})

add_executable(canny canny.cpp)
target_link_libraries(canny ${OpenCV_LIBS})

add_executable(pontilhismo pontilhismo.cpp)
target_link_libraries(pontilhismo ${OpenCV_LIBS})

add_executable(cannypoints cannypoints.cpp)
target_link_libraries(cannypoints ${OpenCV_LIBS})