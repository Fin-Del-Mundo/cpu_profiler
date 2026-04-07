cmake_minimum_required(VERSION 3.10)
project(CpuProfiler CXX)

# 设置 C++ 17 标准 (std::filesystem 必需)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 查找 Python3 库和头文件 (matplotlib-cpp 强依赖)
find_package(Python3 COMPONENTS Development REQUIRED)

include_directories(${CMAKE_CURRENT_SOURCE_DIR}/include)

# 告诉 CMake 生成可执行文件
add_executable(cpu_profiler src/cpu_profiler.cpp)

# 包含 Python3 的头文件路径
target_include_directories(cpu_profiler PRIVATE ${Python3_INCLUDE_DIRS})

# 链接 Python3 库和线程库 (pthread 也是必需的)
target_link_libraries(cpu_profiler PRIVATE Python3::Python pthread)