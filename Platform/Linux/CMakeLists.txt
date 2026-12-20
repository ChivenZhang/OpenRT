cmake_minimum_required(VERSION 3.20)
project(OpenRT-Linux-Vulkan LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(WIN32 OR APPLE)
    message(FATAL_ERROR "Platform/Linux targets Linux (Vulkan + X11).")
endif()

set(OPENRT_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../..")

find_package(Vulkan REQUIRED)
find_package(X11 REQUIRED)

add_executable(OpenRT-Linux-Vulkan
    main.cpp
    "${OPENRT_ROOT}/OpenRT.cpp"
    "${OPENRT_ROOT}/Vulkan.cpp"
)

target_include_directories(OpenRT-Linux-Vulkan PRIVATE
    "${OPENRT_ROOT}"
)

target_compile_definitions(OpenRT-Linux-Vulkan PRIVATE
    OPENRT_STATIC
    VULKAN_IMPLEMENTATION
    VULKAN_FLIPPING_VIEWPORT
)

target_link_libraries(OpenRT-Linux-Vulkan PRIVATE
    Vulkan::Vulkan
    X11::X11
)
