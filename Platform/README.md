# OpenRT Platform Samples

本目录包含 OpenRT 在各平台上的最小三角形样例工程。所有样例都只使用 OpenRT 绘制一个 RGB 三角形，渲染流程参考 `Example/*/Default.cpp`，着色器数据复用 `Example/Slang/*-Default.h`。

| 平台 | 目录 | 渲染后端 | 工程类型 |
| --- | --- | --- | --- |
| Windows | `Platform/Windows` | DirectX 12 | CMake + Win32 |
| Linux | `Platform/Linux` | Vulkan | CMake + X11 |
| macOS | `Platform/MacOS` | Metal | Xcode 工程 |
| Android | `Platform/Android` | Vulkan | Gradle + CMake (NativeActivity) |
| iPhone | `Platform/IPhone` | Metal | Xcode 工程 |
| WebAssembly | `Platform/Wasm` | WebGPU | CMake + Emscripten |

说明：

- macOS / iPhone 目前只生成 Xcode 工程，不参与本机（Windows）编译。
- 所有样例直接编译仓库根目录的 `OpenRT.cpp` 以及对应后端实现文件，不需要先单独构建 OpenRT 库。
- Vulkan 样例（Linux / Android）使用 `Example/Slang/Vulkan-Default.h` 中的 SPIR-V；其中 Android 样例使用 `Platform/Android/app/src/main/cpp/Vulkan-Default11.h` 中的 Vulkan 1.1 / SPIR-V 1.3 兼容版本。DirectX 样例使用 `Example/Slang/DirectX-Default.h`；Metal 样例使用 `Example/Slang/Metal-Default.h`；WebGPU 样例使用 `Example/Slang/WebGPU-Default.h`。

## Windows (DirectX 12)

使用 Win32 创建窗口，D3D12 创建交换链，OpenRT 渲染到离屏纹理后拷贝到交换链。

```powershell
cmake -S Platform/Windows -B Output/Platform-Windows -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build Output/Platform-Windows
Output/Platform-Windows/OpenRT-Windows-DirectX12.exe
```

需要 MSVC（Visual Studio / Build Tools）和 Windows SDK。

## Linux (Vulkan)

使用 X11 创建窗口和 `VK_KHR_xlib_surface` 交换链，OpenRT 渲染到离屏纹理后 blit 到交换链。

```bash
cmake -S Platform/Linux -B Output/Platform-Linux -DCMAKE_BUILD_TYPE=Release
cmake --build Output/Platform-Linux
./Output/Platform-Linux/OpenRT-Linux-Vulkan
```

依赖：支持 Vulkan 1.4 / 所需扩展的驱动、Vulkan SDK、X11 开发包（如 `libx11-dev`）。

## macOS (Metal, Xcode)

用 Xcode 打开：

```text
Platform/MacOS/OpenRT-MacOS.xcodeproj
```

选择 `OpenRT-MacOS` scheme 运行。工程使用 AppKit + `CAMetalLayer` + 仓库中的 `metal-cpp` 头文件，并直接编译 `OpenRT.cpp`、`Metal.cpp` 和 `main.mm`（Objective-C++）。

## Android (Vulkan)

使用 `android.app.NativeActivity` + `android_native_app_glue` + Vulkan 动态渲染，无 Java 代码。工程配置：

- `compileSdk 34`、`targetSdk 34`、`minSdk 33`
- OpenRT Vulkan 后端在支持 Vulkan 1.3 的设备上使用动态渲染，在 Vulkan 1.1/1.2 设备上自动回退到传统 RenderPass/Framebuffer 路径（例如 Adreno 730 的 Vulkan 1.1 驱动）
- `buildToolsVersion 38.0.0-rc2`
- `ndkVersion 30.0.16248370`
- CMake `4.1.2`
- ABI: `arm64-v8a`
- STL: `c++_shared`

本机 SDK 位于 `D:\Android\Sdk`，JDK 可使用 Android Studio 自带 JBR：

```powershell
$env:ANDROID_HOME = 'D:\Android\Sdk'
$env:JAVA_HOME = 'D:\Program Files\Android\Android Studio\jbr'
Platform\Android\gradlew.bat -p Platform/Android assembleDebug
```

产物：`Platform/Android/app/build/outputs/apk/debug/app-debug.apk`。

也可以直接用 Android Studio 打开 `Platform/Android` 目录。首次构建前请确认 SDK Manager 中已安装 NDK `30.0.16248370` 和 CMake `4.1.2`；若在你的机器上 SDK 路径不同，请通过 `ANDROID_HOME` 或 `local.properties` 指定。

## iPhone (Metal, Xcode)

用 Xcode 打开：

```text
Platform/IPhone/OpenRT-IPhone.xcodeproj
```

选择 `OpenRT-IPhone` scheme。工程使用 UIKit + `CAMetalLayer` + `CADisplayLink` + `metal-cpp`，直接编译 `OpenRT.cpp`、`Metal.cpp` 和 `main.mm`。真机运行需要在 Xcode 的 Signing & Capabilities 中选择自己的开发团队。

## WebAssembly (WebGPU)

使用 Emscripten 的 `emdawnwebgpu` port，页面使用自定义 `shell.html` 中的 `<canvas id="canvas">`，无需 SDL。

本机 Emscripten 位于 `D:\GithubProject\emsdk`：

```powershell
call D:\GithubProject\emsdk\emsdk_env.bat
emcmake cmake -S Platform/Wasm -B Output/Platform-Wasm -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build Output/Platform-Wasm
```

产物：`Output/Platform-Wasm/OpenRT-Wasm-WebGPU.html`。请通过 HTTP 服务打开（例如 `python -m http.server -d Output/Platform-Wasm`），并使用支持 WebGPU 的浏览器访问该页面。
