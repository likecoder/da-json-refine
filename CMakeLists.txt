cmake_minimum_required(VERSION 3.10)
project(json_refine)

# 设置C++标准
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)

# 编译选项
add_compile_options(-Wall -Wextra -pedantic)

# 生成可执行文件
add_executable(json_refine json_refine.cpp)

# 安装目标
install(TARGETS json_refine DESTINATION bin)
