cmake_minimum_required(VERSION 3.16)
project(Hello)

# 全局 C++ 标准
set(CMAKE_CXX_STANDARD 17)

# --- 变量与路径 ---
# 头文件目录 (PUBLIC 供下游目标继承)
set(Hello_INC_DIR ${CMAKE_SOURCE_DIR}/include)
# 源文件目录
set(Hello_SRC_DIR ${CMAKE_SOURCE_DIR}/src)

# --- 收集源文件 ---
set(Hello_SOURCES
    ${Hello_SRC_DIR}/main.cpp
    ${Hello_SRC_DIR}/de_define.cpp
)

# 查找 OpenCV 包
find_package(OpenCV REQUIRED)

# 打印 OpenCV 信息用于调试
message(STATUS "OpenCV include dirs: ${OpenCV_INCLUDE_DIRS}")
message(STATUS "OpenCV libraries: ${OpenCV_LIBS}")

# --- 可执行目标 ---
add_executable(Hello ${Hello_SOURCES})

# 头文件搜索路径
target_include_directories(Hello
    PUBLIC
    $<BUILD_INTERFACE:${Hello_INC_DIR}>
    $<INSTALL_INTERFACE:include>
)

# 修正拼写错误：DTRS -> DIRS
target_include_directories(Hello PUBLIC ${OpenCV_INCLUDE_DIRS})
target_link_libraries(Hello ${OpenCV_LIBS})