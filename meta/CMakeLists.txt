cmake_minimum_required(VERSION 3.10)
project(container_loading_grasp CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

add_executable(clp
  src/main.cpp
  src/instance.cpp
  src/arrangement.cpp
  src/constructor.cpp
  src/grasp.cpp
  src/stability.cpp
  src/validator.cpp
)
