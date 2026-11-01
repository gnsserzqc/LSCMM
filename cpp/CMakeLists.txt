# -----------------------------------------------------------------------------
# LSCMM backend CMake project.
# 该工程作为顶层 Qt 工程的子目录被 add_subdirectory(LSCMM) 编译。
# 后端可执行目标名必须保持为 LSCMM，Qt 前端会按该目标名复制程序到 app/。
# -----------------------------------------------------------------------------

cmake_minimum_required(VERSION 3.5)

project(LSCMM)
include(CTest)
if(BUILD_TESTING)
    add_executable(test_position_output src/processing/position_output_test.cc)
    target_include_directories(test_position_output PRIVATE src/processing)
    target_compile_features(test_position_output PRIVATE cxx_std_20)
    add_test(NAME position_output_xyz COMMAND test_position_output)
    add_executable(test_interpolation_window src/io/interpolation_window_test.cc)
    target_include_directories(test_interpolation_window PRIVATE src/io)
    target_compile_features(test_interpolation_window PRIVATE cxx_std_20)
    add_test(NAME interpolation_window_boundaries COMMAND test_interpolation_window)
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 编码设置
if(MSVC)
    add_compile_options(/utf-8)
else()
    add_compile_options(-finput-charset=UTF-8 -fexec-charset=UTF-8)
endif()

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

# 生成静态库
file(GLOB_RECURSE MGUT_SOURCES CONFIGURE_DEPENDS "./src/*.cpp")
list(FILTER MGUT_SOURCES EXCLUDE REGEX "/modes/")
add_library(mgut STATIC ${MGUT_SOURCES})
target_compile_features(mgut PUBLIC cxx_std_20)


# 添加Eigen库目录
target_include_directories(mgut PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
    "${CMAKE_CURRENT_SOURCE_DIR}/thirdparty/Eigen/eigen-3.4.0/Eigen"
)

file(GLOB MODE_SOURCES CONFIGURE_DEPENDS "./src/modes/*.cpp")
add_executable(LSCMM
    apps/cli/main.cpp
    ${MODE_SOURCES}
)
target_compile_features(LSCMM PRIVATE cxx_std_20)
target_include_directories(LSCMM PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src/modes")
target_link_libraries(LSCMM PRIVATE mgut)



if(CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(STATUS "Target is 64-bit")
else()
    message(STATUS "Target is 32-bit")
endif()
