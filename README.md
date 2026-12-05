# GraphicsEngine

macOS graphics engine (C++23) using SDL3, Vulkan (via MoltenVK) and Metal 4 (metal-cpp).

## Screenshots

![Colour-blended triangle rendered with Vulkan](screenshots/triangle.png)

## Requirements

- macOS on Apple Silicon, with a Metal 4 capable OS/SDK (shaders are built with `-std=metal4.0`)
- Xcode with the Metal toolchain (`xcrun metal` / `xcrun metallib` must work)
- CMake 3.24+
- A C++23 compiler (Apple clang from Xcode)
- Vulkan SDK from LunarG (https://vulkan.lunarg.com), which provides the Vulkan loader and MoltenVK
  (CMake runs `find_package(Vulkan REQUIRED)`)
- Git, for the submodules

Install the tools with Homebrew:

```sh
brew install cmake
xcodebuild -downloadComponent MetalToolchain   # if `xcrun metal` is missing
```

## Libraries

These are vendored in `external/` (no install needed) and built by CMake:

| Library | Use |
|---|---|
| SDL3 | windowing, input, events |
| GLFW | windowing |
| GLM | CPU-side maths |
| Dear ImGui | UI (SDL3 backend) |
| meshoptimizer | meshlets, mesh optimisation |
| Metal-cpp | C++ bindings for Metal |
| Vulkan-Headers | Vulkan headers |
| assimp, JoltPhysics, miniaudio, stb | model loading, physics, audio, images (present in `external/`, not linked yet) |

Apple frameworks linked: Metal, MetalFX, Foundation, QuartzCore.

If the submodules are empty after cloning:

```sh
git submodule update --init --recursive
```

## Build

```sh
cmake -B build            # Debug by default
cmake --build build -j
```

For a Release build: `cmake -B build -DCMAKE_BUILD_TYPE=Release`. Configuring does not compile; always run
`cmake --build build` after changing code, or the old binary runs.

Vulkan validation layers (`VK_LAYER_KHRONOS_validation`) and the debug messenger are enabled in Debug builds and
disabled when `NDEBUG` is defined (Release). They need the Vulkan SDK installed so the loader can find the layer.

If CMake cannot find Vulkan, point it at the SDK:

```sh
cmake -B build -DCMAKE_PREFIX_PATH=$HOME/VulkanSDK/<version>/macOS
```

The build also compiles `shaders/*.metal` into `build/shaders.metallib`.

## Run

```sh
cmake --build build --target run   # rebuilds if needed, then runs
```

or run the binary directly after building: `./build/GraphicsEngine`. Validation errors print to stderr with the
prefix `validation layer:`.

If the Vulkan loader can't find a driver, set `VK_ICD_FILENAMES` to the MoltenVK ICD from the SDK.
