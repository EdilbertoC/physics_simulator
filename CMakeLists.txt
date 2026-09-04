cmake_minimum_required(VERSION 3.24)
project(gpu_playground LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Vulkan REQUIRED)

add_executable(sinal_de_vida src/main.cpp
        src/VkHelper/Init.cpp
        include/VkHelper/Init.h)

target_include_directories(sinal_de_vida PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(sinal_de_vida PRIVATE Vulkan::Vulkan)