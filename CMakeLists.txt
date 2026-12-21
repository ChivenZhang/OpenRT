cmake_minimum_required(VERSION 3.0...4.0)
project(OpenRT)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})

include_directories(${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}/include)
if(CMAKE_BUILD_TYPE MATCHES Debug)
    link_directories(${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}/debug/lib)
else()
    link_directories(${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}/lib)
endif()

# add_definitions(-DOPENRT_STATIC)

option(OPENGL_IMPLEMENTATION "Enable OpenGL rendering backend" OFF)
option(VULKAN_IMPLEMENTATION "Enable Vulkan rendering backend" OFF)
option(DIRECTX_IMPLEMENTATION "Enable DirectX rendering backend" OFF)
option(METAL_IMPLEMENTATION "Enable Metal rendering backend" OFF)
option(WEBGPU_IMPLEMENTATION "Enable WebGPU rendering backend" OFF)

if(OPENGL_IMPLEMENTATION)
    add_definitions(-DOPENGL_IMPLEMENTATION)
endif()
if(VULKAN_IMPLEMENTATION)
    add_definitions(-DVULKAN_IMPLEMENTATION)
    add_definitions(-DVULKAN_FLIPPING_VIEWPORT)
endif()
if(DIRECTX_IMPLEMENTATION)
    add_definitions(-DDIRECTX_IMPLEMENTATION)
endif()
if(METAL_IMPLEMENTATION)
    add_definitions(-DMETAL_IMPLEMENTATION)
endif()
if(WEBGPU_IMPLEMENTATION)
    add_definitions(-DWEBGPU_IMPLEMENTATION)
endif()

add_library(OpenRT STATIC
        OpenRT.cpp
        OpenGL.cpp
        Vulkan.cpp
        DirectX.cpp
        Metal.cpp
        WebGPU.cpp
)
target_compile_definitions(OpenRT PUBLIC OPENRT_EXPORTS)
find_package(Stb REQUIRED)
target_include_directories(OpenRT PRIVATE ${Stb_INCLUDE_DIR})

if(OPENGL_IMPLEMENTATION AND NOT EMSCRIPTEN AND NOT ANDROID)
    find_package(GLEW CONFIG REQUIRED)
    target_link_libraries(OpenRT PRIVATE GLEW::GLEW)
endif()
if(VULKAN_IMPLEMENTATION)
    find_package(Vulkan REQUIRED)
    target_link_libraries(OpenRT PRIVATE Vulkan::Vulkan)
endif()
if(DIRECTX_IMPLEMENTATION AND WIN32)
    target_link_libraries(OpenRT PRIVATE d3d12 dxgi)
endif()
if(METAL_IMPLEMENTATION AND APPLE)
    target_include_directories(OpenRT PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/metal-cpp)
    target_link_libraries(OpenRT PRIVATE "-framework Metal" "-framework MetalKit" "-framework AppKit" "-framework Foundation" "-framework QuartzCore")
endif()
if(WEBGPU_IMPLEMENTATION AND EMSCRIPTEN)
    target_compile_options(OpenRT PRIVATE "SHELL:--use-port=emdawnwebgpu")
endif()

if(NOT EMSCRIPTEN AND NOT ANDROID)
#=======================OpenGL==========================

if(OPENGL_IMPLEMENTATION)

add_executable(OpenGL-Default Example/OpenGL/Default.cpp)
add_dependencies(OpenGL-Default OpenRT)
target_link_libraries(OpenGL-Default PRIVATE OpenRT)
find_package(SDL3 CONFIG REQUIRED)
target_link_libraries(OpenGL-Default PRIVATE SDL3::SDL3)
find_package(glm CONFIG REQUIRED)
target_link_libraries(OpenGL-Default PRIVATE glm::glm)

add_executable(OpenGL-Meshlet Example/OpenGL/Meshlet.cpp)
add_dependencies(OpenGL-Meshlet OpenRT)
target_link_libraries(OpenGL-Meshlet PRIVATE OpenRT)
find_package(SDL3 CONFIG REQUIRED)
target_link_libraries(OpenGL-Meshlet PRIVATE SDL3::SDL3)
find_package(glm CONFIG REQUIRED)
target_link_libraries(OpenGL-Meshlet PRIVATE glm::glm)

add_executable(OpenGL-Render Example/OpenGL/Render.cpp)
add_dependencies(OpenGL-Render OpenRT)
target_link_libraries(OpenGL-Render PRIVATE OpenRT)
find_package(SDL3 CONFIG REQUIRED)
target_link_libraries(OpenGL-Render PRIVATE SDL3::SDL3)
find_package(glm CONFIG REQUIRED)
target_link_libraries(OpenGL-Render PRIVATE glm::glm)

add_executable(OpenGL-Transfer Example/OpenGL/Transfer.cpp)
add_dependencies(OpenGL-Transfer OpenRT)
target_link_libraries(OpenGL-Transfer PRIVATE OpenRT)
find_package(SDL3 CONFIG REQUIRED)
target_link_libraries(OpenGL-Transfer PRIVATE SDL3::SDL3)
find_package(glm CONFIG REQUIRED)
target_link_libraries(OpenGL-Transfer PRIVATE glm::glm)

add_executable(OpenGL-Bindless Example/OpenGL/Bindless.cpp)
add_dependencies(OpenGL-Bindless OpenRT)
target_link_libraries(OpenGL-Bindless PRIVATE OpenRT)
find_package(SDL3 CONFIG REQUIRED)
target_link_libraries(OpenGL-Bindless PRIVATE SDL3::SDL3)
find_package(glm CONFIG REQUIRED)
target_link_libraries(OpenGL-Bindless PRIVATE glm::glm)

add_executable(OpenGL-Instance Example/OpenGL/Instance.cpp)
add_dependencies(OpenGL-Instance OpenRT)
target_link_libraries(OpenGL-Instance PRIVATE OpenRT)
find_package(SDL3 CONFIG REQUIRED)
target_link_libraries(OpenGL-Instance PRIVATE SDL3::SDL3)
find_package(glm CONFIG REQUIRED)
target_link_libraries(OpenGL-Instance PRIVATE glm::glm)

endif()

#=======================Vulkan==========================

if(VULKAN_IMPLEMENTATION)

add_executable(Vulkan-Default Example/Vulkan/Default.cpp)
add_dependencies(Vulkan-Default OpenRT)
target_link_libraries(Vulkan-Default PRIVATE OpenRT)
find_package(SDL3 CONFIG REQUIRED)
target_link_libraries(Vulkan-Default PRIVATE SDL3::SDL3)
target_link_libraries(Vulkan-Default PRIVATE Vulkan::Vulkan)

add_executable(Vulkan-Render Example/Vulkan/Render.cpp)
add_dependencies(Vulkan-Render OpenRT)
target_link_libraries(Vulkan-Render PRIVATE OpenRT)
find_package(SDL3 CONFIG REQUIRED)
target_link_libraries(Vulkan-Render PRIVATE SDL3::SDL3)
find_package(glm CONFIG REQUIRED)
target_link_libraries(Vulkan-Render PRIVATE glm::glm)
target_link_libraries(Vulkan-Render PRIVATE Vulkan::Vulkan)

add_executable(Vulkan-Bindless Example/Vulkan/Bindless.cpp)
add_dependencies(Vulkan-Bindless OpenRT)
target_link_libraries(Vulkan-Bindless PRIVATE OpenRT)
find_package(SDL3 CONFIG REQUIRED)
target_link_libraries(Vulkan-Bindless PRIVATE SDL3::SDL3)
find_package(glm CONFIG REQUIRED)
target_link_libraries(Vulkan-Bindless PRIVATE glm::glm)
target_link_libraries(Vulkan-Bindless PRIVATE Vulkan::Vulkan)

add_executable(Vulkan-Instance Example/Vulkan/Instance.cpp)
add_dependencies(Vulkan-Instance OpenRT)
target_link_libraries(Vulkan-Instance PRIVATE OpenRT)
find_package(SDL3 CONFIG REQUIRED)
target_link_libraries(Vulkan-Instance PRIVATE SDL3::SDL3)
find_package(glm CONFIG REQUIRED)
target_link_libraries(Vulkan-Instance PRIVATE glm::glm)
target_link_libraries(Vulkan-Instance PRIVATE Vulkan::Vulkan)

endif()

#=======================DirectX==========================

if(DIRECTX_IMPLEMENTATION AND WIN32)
add_executable(DirectX-Default Example/DirectX/Default.cpp)
add_dependencies(DirectX-Default OpenRT)
target_link_libraries(DirectX-Default PRIVATE OpenRT)
find_package(SDL3 CONFIG REQUIRED)
target_link_libraries(DirectX-Default PRIVATE SDL3::SDL3)
target_link_libraries(DirectX-Default PRIVATE d3d12 dxgi d3dcompiler)

add_executable(DirectX-Render Example/DirectX/Render.cpp)
add_dependencies(DirectX-Render OpenRT)
target_link_libraries(DirectX-Render PRIVATE OpenRT)
find_package(SDL3 CONFIG REQUIRED)
target_link_libraries(DirectX-Render PRIVATE SDL3::SDL3)
find_package(glm CONFIG REQUIRED)
target_link_libraries(DirectX-Render PRIVATE glm::glm)
target_link_libraries(DirectX-Render PRIVATE d3d12 dxgi d3dcompiler)

add_executable(DirectX-Bindless Example/DirectX/Bindless.cpp)
add_dependencies(DirectX-Bindless OpenRT)
target_link_libraries(DirectX-Bindless PRIVATE OpenRT)
find_package(SDL3 CONFIG REQUIRED)
target_link_libraries(DirectX-Bindless PRIVATE SDL3::SDL3)
find_package(glm CONFIG REQUIRED)
target_link_libraries(DirectX-Bindless PRIVATE glm::glm)
target_link_libraries(DirectX-Bindless PRIVATE d3d12 dxgi d3dcompiler)

add_executable(DirectX-Instance Example/DirectX/Instance.cpp)
add_dependencies(DirectX-Instance OpenRT)
target_link_libraries(DirectX-Instance PRIVATE OpenRT)
find_package(SDL3 CONFIG REQUIRED)
target_link_libraries(DirectX-Instance PRIVATE SDL3::SDL3)
find_package(glm CONFIG REQUIRED)
target_link_libraries(DirectX-Instance PRIVATE glm::glm)
target_link_libraries(DirectX-Instance PRIVATE d3d12 dxgi d3dcompiler)
endif()

#=======================Metal==========================

if(METAL_IMPLEMENTATION AND APPLE)
add_executable(Metal-Default Example/Metal/Default.cpp)
add_dependencies(Metal-Default OpenRT)
target_compile_definitions(Metal-Default PRIVATE METAL_IMPLEMENTATION)
target_include_directories(Metal-Default PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/metal-cpp)
target_link_libraries(Metal-Default PRIVATE OpenRT)
find_package(SDL3 CONFIG REQUIRED)
target_link_libraries(Metal-Default PRIVATE SDL3::SDL3)
target_link_libraries(Metal-Default PRIVATE "-framework Metal" "-framework QuartzCore" "-framework Foundation")

add_executable(Metal-Render Example/Metal/Render.cpp)
add_dependencies(Metal-Render OpenRT)
target_compile_definitions(Metal-Render PRIVATE METAL_IMPLEMENTATION)
target_include_directories(Metal-Render PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/metal-cpp)
target_link_libraries(Metal-Render PRIVATE OpenRT)
find_package(SDL3 CONFIG REQUIRED)
target_link_libraries(Metal-Render PRIVATE SDL3::SDL3)
find_package(glm CONFIG REQUIRED)
target_link_libraries(Metal-Render PRIVATE glm::glm)
target_link_libraries(Metal-Render PRIVATE "-framework Metal" "-framework QuartzCore" "-framework Foundation")

add_executable(Metal-Bindless Example/Metal/Bindless.cpp)
add_dependencies(Metal-Bindless OpenRT)
target_compile_definitions(Metal-Bindless PRIVATE METAL_IMPLEMENTATION)
target_include_directories(Metal-Bindless PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/metal-cpp)
target_link_libraries(Metal-Bindless PRIVATE OpenRT)
find_package(SDL3 CONFIG REQUIRED)
target_link_libraries(Metal-Bindless PRIVATE SDL3::SDL3)
find_package(glm CONFIG REQUIRED)
target_link_libraries(Metal-Bindless PRIVATE glm::glm)
target_link_libraries(Metal-Bindless PRIVATE "-framework Metal" "-framework QuartzCore" "-framework Foundation")

add_executable(Metal-Instance Example/Metal/Instance.cpp)
add_dependencies(Metal-Instance OpenRT)
target_compile_definitions(Metal-Instance PRIVATE METAL_IMPLEMENTATION)
target_include_directories(Metal-Instance PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/metal-cpp)
target_link_libraries(Metal-Instance PRIVATE OpenRT)
find_package(SDL3 CONFIG REQUIRED)
target_link_libraries(Metal-Instance PRIVATE SDL3::SDL3)
find_package(glm CONFIG REQUIRED)
target_link_libraries(Metal-Instance PRIVATE glm::glm)
target_link_libraries(Metal-Instance PRIVATE "-framework Metal" "-framework QuartzCore" "-framework Foundation")
endif()
endif()

#=======================WebGPU==========================

if(EMSCRIPTEN AND WEBGPU_IMPLEMENTATION)
add_executable(WebGPU-Default Example/WebGPU/Default.cpp)
add_dependencies(WebGPU-Default OpenRT)
target_compile_definitions(WebGPU-Default PRIVATE WEBGPU_IMPLEMENTATION)
target_include_directories(WebGPU-Default PRIVATE ${Stb_INCLUDE_DIR})
target_compile_options(WebGPU-Default PRIVATE "SHELL:-sUSE_SDL=3" "SHELL:--use-port=emdawnwebgpu")
target_link_libraries(WebGPU-Default PRIVATE OpenRT)
target_link_options(WebGPU-Default PRIVATE
    "SHELL:-sUSE_SDL=3"
    "SHELL:--use-port=emdawnwebgpu"
    "SHELL:-sALLOW_MEMORY_GROWTH=1"
)
set_target_properties(WebGPU-Default PROPERTIES SUFFIX ".html")

add_executable(WebGPU-Render Example/WebGPU/Render.cpp)
add_dependencies(WebGPU-Render OpenRT)
target_compile_definitions(WebGPU-Render PRIVATE WEBGPU_IMPLEMENTATION)
target_include_directories(WebGPU-Render PRIVATE ${Stb_INCLUDE_DIR})
target_compile_options(WebGPU-Render PRIVATE "SHELL:-sUSE_SDL=3" "SHELL:--use-port=emdawnwebgpu")
target_link_libraries(WebGPU-Render PRIVATE OpenRT)
find_package(glm CONFIG REQUIRED)
target_link_libraries(WebGPU-Render PRIVATE glm::glm)
target_link_options(WebGPU-Render PRIVATE
    "SHELL:-sUSE_SDL=3"
    "SHELL:--use-port=emdawnwebgpu"
    "SHELL:-sALLOW_MEMORY_GROWTH=1"
    "SHELL:--preload-file ${CMAKE_SOURCE_DIR}/Earth.png@Earth.png"
)
set_target_properties(WebGPU-Render PROPERTIES SUFFIX ".html")

add_executable(WebGPU-Bindless Example/WebGPU/Bindless.cpp)
add_dependencies(WebGPU-Bindless OpenRT)
target_compile_definitions(WebGPU-Bindless PRIVATE WEBGPU_IMPLEMENTATION)
target_include_directories(WebGPU-Bindless PRIVATE ${Stb_INCLUDE_DIR})
target_compile_options(WebGPU-Bindless PRIVATE "SHELL:-sUSE_SDL=3" "SHELL:--use-port=emdawnwebgpu")
target_link_libraries(WebGPU-Bindless PRIVATE OpenRT)
find_package(glm CONFIG REQUIRED)
target_link_libraries(WebGPU-Bindless PRIVATE glm::glm)
target_link_options(WebGPU-Bindless PRIVATE
    "SHELL:-sUSE_SDL=3"
    "SHELL:--use-port=emdawnwebgpu"
    "SHELL:-sALLOW_MEMORY_GROWTH=1"
    "SHELL:--preload-file ${CMAKE_SOURCE_DIR}/Example/OpenGL/Default.png@Example/OpenGL/Default.png"
    "SHELL:--preload-file ${CMAKE_SOURCE_DIR}/Example/OpenGL/Example.png@Example/OpenGL/Example.png"
    "SHELL:--preload-file ${CMAKE_SOURCE_DIR}/Example/OpenGL/Meshlet.png@Example/OpenGL/Meshlet.png"
    "SHELL:--preload-file ${CMAKE_SOURCE_DIR}/Example/OpenGL/Render.png@Example/OpenGL/Render.png"
)
set_target_properties(WebGPU-Bindless PROPERTIES SUFFIX ".html")

add_executable(WebGPU-Instance Example/WebGPU/Instance.cpp)
add_dependencies(WebGPU-Instance OpenRT)
target_compile_definitions(WebGPU-Instance PRIVATE WEBGPU_IMPLEMENTATION)
target_include_directories(WebGPU-Instance PRIVATE ${Stb_INCLUDE_DIR})
target_compile_options(WebGPU-Instance PRIVATE "SHELL:-sUSE_SDL=3" "SHELL:--use-port=emdawnwebgpu")
target_link_libraries(WebGPU-Instance PRIVATE OpenRT)
find_package(glm CONFIG REQUIRED)
target_link_libraries(WebGPU-Instance PRIVATE glm::glm)
target_link_options(WebGPU-Instance PRIVATE
    "SHELL:-sUSE_SDL=3"
    "SHELL:--use-port=emdawnwebgpu"
    "SHELL:-sALLOW_MEMORY_GROWTH=1"
    "SHELL:--preload-file ${CMAKE_SOURCE_DIR}/Example/OpenGL/Default.png@Example/OpenGL/Default.png"
    "SHELL:--preload-file ${CMAKE_SOURCE_DIR}/Example/OpenGL/Example.png@Example/OpenGL/Example.png"
    "SHELL:--preload-file ${CMAKE_SOURCE_DIR}/Example/OpenGL/Meshlet.png@Example/OpenGL/Meshlet.png"
    "SHELL:--preload-file ${CMAKE_SOURCE_DIR}/Example/OpenGL/Render.png@Example/OpenGL/Render.png"
)
set_target_properties(WebGPU-Instance PROPERTIES SUFFIX ".html")
endif()
