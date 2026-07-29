cmake_minimum_required(VERSION 2.5)
project(myMuduo)

#muduo库编译成so 动态库，设置动态库的路径,放在根目录下lib
set(LIBRARY_OUTPUT_PATH ${PROJECT_SOURCE_DIR}/lib)
#设置调试信息,c++标准
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -g -std=c++11")
#定义参与编译的源文件
aux_source_directory(. SRC_LIST)

add_library(myMuduo SHARED ${SRC_LIST}
    InetAddress.hpp)