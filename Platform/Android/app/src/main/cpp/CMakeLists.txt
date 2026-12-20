cmake_minimum_required(VERSION 3.22)
project(openrt_android_vulkan LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(OPENRT_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../../../../../..")

if(NOT ANDROID_NDK)
    set(ANDROID_NDK "${CMAKE_ANDROID_NDK}")
endif()

add_library(native_app_glue STATIC
    "${ANDROID_NDK}/sources/android/native_app_glue/android_native_app_glue.c"
)
target_include_directories(native_app_glue PUBLIC
    "${ANDROID_NDK}/sources/android/native_app_glue"
)
target_link_libraries(native_app_glue PUBLIC android log)

add_library(openrt_android_vulkan SHARED
    main.cpp
    "${OPENRT_ROOT}/OpenRT.cpp"
    "${OPENRT_ROOT}/Vulkan.cpp"
)

target_include_directories(openrt_android_vulkan PRIVATE
    "${OPENRT_ROOT}"
)

target_compile_definitions(openrt_android_vulkan PRIVATE
    OPENRT_STATIC
    VULKAN_IMPLEMENTATION
    VULKAN_FLIPPING_VIEWPORT
)

target_link_libraries(openrt_android_vulkan PRIVATE
    native_app_glue
    android
    log
    vulkan
)

target_link_options(openrt_android_vulkan PRIVATE
    "-uANativeActivity_onCreate"
)
