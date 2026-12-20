cmake_minimum_required(VERSION 3.20)
project(OpenRT-Windows-DirectX12 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT WIN32)
    message(FATAL_ERROR "Platform/Windows targets Windows (DirectX 12).")
endif()

set(OPENRT_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../..")

add_executable(OpenRT-Windows-DirectX12
    main.cpp
    "${OPENRT_ROOT}/OpenRT.cpp"
    "${OPENRT_ROOT}/DirectX.cpp"
)

target_include_directories(OpenRT-Windows-DirectX12 PRIVATE
    "${OPENRT_ROOT}"
)

target_compile_definitions(OpenRT-Windows-DirectX12 PRIVATE
    OPENRT_STATIC
    DIRECTX_IMPLEMENTATION
    NOMINMAX
    WIN32_LEAN_AND_MEAN
)

target_link_libraries(OpenRT-Windows-DirectX12 PRIVATE
    d3d12
    dxgi
    d3dcompiler
)
