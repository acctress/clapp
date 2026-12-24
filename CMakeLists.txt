cmake_minimum_required(VERSION 3.25)
project(clapp VERSION 0.1.0 LANGUAGES CXX)

add_library(clapp INTERFACE)
add_library(clapp::clapp ALIAS clapp)
target_include_directories(clapp INTERFACE include)
target_compile_features(clapp INTERFACE cxx_std_23)
