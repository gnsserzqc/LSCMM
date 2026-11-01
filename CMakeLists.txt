cmake_minimum_required(VERSION 3.16)
project(LSCMMAutomation LANGUAGES C CXX)
add_subdirectory(cpp)
install(TARGETS LSCMM RUNTIME DESTINATION bin)
