cmake_minimum_required(VERSION 3.20)
project(OpenRT-Wasm-WebGPU LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT EMSCRIPTEN)
    message(FATAL_ERROR "Configure this sample with emcmake (Emscripten toolchain).")
endif()

set(OPENRT_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../..")

add_executable(OpenRT-Wasm-WebGPU
    main.cpp
    "${OPENRT_ROOT}/OpenRT.cpp"
    "${OPENRT_ROOT}/WebGPU.cpp"
)

target_include_directories(OpenRT-Wasm-WebGPU PRIVATE
    "${OPENRT_ROOT}"
)

target_compile_definitions(OpenRT-Wasm-WebGPU PRIVATE
    OPENRT_STATIC
    WEBGPU_IMPLEMENTATION
)

target_compile_options(OpenRT-Wasm-WebGPU PRIVATE
    "SHELL:--use-port=emdawnwebgpu"
)

target_link_options(OpenRT-Wasm-WebGPU PRIVATE
    "SHELL:--use-port=emdawnwebgpu"
    "SHELL:-sALLOW_MEMORY_GROWTH=1"
    "SHELL:--shell-file ${CMAKE_CURRENT_SOURCE_DIR}/shell.html"
)

set_target_properties(OpenRT-Wasm-WebGPU PROPERTIES SUFFIX ".html")
