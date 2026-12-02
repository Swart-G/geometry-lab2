cmake_minimum_required(VERSION 4.4)

project(geomrtey_lab2 LANGUAGES CXX)

add_executable(geomrtey_lab2 main.cpp)

target_compile_features(geomrtey_lab2 PRIVATE cxx_std_20)

target_include_directories(geomrtey_lab2 PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)