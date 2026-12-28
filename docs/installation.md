title: Installation
group: Get Started
summary: Add Morphglass to a CMake project and build it for your platform.

## Requirements

- CMake, and Clang or GCC with C++20.
- Python 3, for the scripts that fetch the renderer and pack the symbols.
- On Linux: SDL 3.4, Pango, the Vulkan headers and loader, and `glslc`.

On Arch Linux:

```sh
sudo pacman -S cmake ninja clang python sdl3 pango \
    vulkan-headers vulkan-icd-loader shaderc inter-font
```

## Add it to your project

CMake fetches the library, and the renderer with it. Link the host of the platform you build for, which brings the library.

```cmake
cmake_minimum_required(VERSION 3.28)
project(Hello LANGUAGES C CXX)

include(FetchContent)
set(MORPHGLASS_BUILD_SDL ON) # The host for Linux and Windows
FetchContent_Declare(morphglass
    GIT_REPOSITORY https://github.com/Niiihuel/Morphglass.git
    GIT_TAG v{{version}}
    EXCLUDE_FROM_ALL)
FetchContent_MakeAvailable(morphglass)

add_executable(Hello main.cpp)
target_link_libraries(Hello PRIVATE Morphglass::SDL)
morphglass_add_system_resources(Hello) # The symbols, beside the executable
```

```sh
cmake -G Ninja -S . -B build -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++
cmake --build build --target Hello
```

Change the version to take a newer one: until 1.0 any of them may change the API. To use a copy of the renderer that you have, pass `-DMORPHGLASS_LIGHTMORPH_SOURCE_DIR=/path/to/Lightmorph`.

## Hosts

A host opens the window, gives the library its events and draws its layers.

| Platform | Target | Renderer |
| --- | --- | --- |
| Linux, Windows | `Morphglass::SDL` | Vulkan |
| Web | `Morphglass::Web` | WebGPU or WebGL 2 |
| macOS | `Morphglass::AppKit` | Metal |
| iOS, tvOS | `Morphglass::UIKit` | Metal |
| Android | `Morphglass::Android` | Vulkan |

[Platforms](../platforms/) says how far along each one is.

## Options

| Option | What it does |
| --- | --- |
| `MORPHGLASS_BUILD_SDL` | Builds the host for Linux |
| `MORPHGLASS_BUILD_APPKIT` | Builds the host for macOS |
| `MORPHGLASS_BUILD_TESTS` | Builds the tests |
| `MORPHGLASS_LIGHTMORPH_SOURCE_DIR` | Uses a copy of Lightmorph you have |
| `MORPHGLASS_FETCH_LIGHTMORPH=OFF` | Never uses the network |
| `MORPHGLASS_SYSTEM_SYMBOLS_DIR` | Uses your own set of symbols |

## Run the gallery

The gallery has every component on this site, as an app.

```sh
git clone https://github.com/Niiihuel/Morphglass
cd Morphglass
cmake -G Ninja -S . -B .build/linux -DCMAKE_BUILD_TYPE=Release -DMORPHGLASS_BUILD_SDL=ON \
    -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++
cmake --build .build/linux
.build/linux/KitGallery
```
