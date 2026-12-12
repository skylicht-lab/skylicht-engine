# Engine libraries and CMake dependencies

This guide describes how the libraries in this checkout fit together, based on their `CMakeLists.txt` files. Read it before [Architecture.md](Architecture.md), which explains runtime objects and systems. Arrows and dependency tables below describe build/link relationships; they do not describe runtime ownership.

## 1. Build entry points

The root [CMakeLists.txt](../CMakeLists.txt) configures the platform, library type, output paths, and enabled projects. It includes [SkylichtConfig.cmake](../SkylichtConfig.cmake) for feature options and [PlatformConfig.cmake](../PlatformConfig.cmake) for platform adjustments.

The root always adds `ThirdParty`, `Irrlicht`, `System`, `Engine`, and `Client`. Other libraries are added conditionally. The order of directory declarations alone does not define dependencies: use each target's `target_link_libraries(...)` declarations to understand the link graph.

There is no single library target named `Skylicht` in these files. `Projects/Skylicht` groups several targets, including `Engine`, `System`, `Client`, and optional feature libraries.

## 2. Foundation and application layers

```mermaid
flowchart TD
    App[Application / SampleHelloWorld] --> Client
    Client --> Engine
    Client -. enabled features .-> Features[Components / Collision / Physics / Lightmapper / UserInterface / Network / Graph]
    Features --> Engine
    Engine --> Irrlicht
    Engine --> System
    Engine -. BUILD_SKYLICHT_AUDIO .-> Audio
    Irrlicht --> ThirdParty
    Audio --> System
    Audio --> ThirdParty
    System -. selected platforms .-> ThirdParty
```

Each arrow means the source target links to the destination. This is a simplified graph; the tables below provide additional direct dependencies and conditions.

| Layer / target | Role and relationship | CMake source |
| --- | --- | --- |
| `ThirdParty` | Bundles third-party source code into one target: compression, image codecs, JSON, AES, and optional font, HTTP, and MP3 support. It is shared by Irrlicht and other modules. | [ThirdParty](../Projects/ThirdParty/CMakeLists.txt) |
| `Irrlicht` | Low-level device, graphics, and platform foundation used by Skylicht. Links directly to `ThirdParty` and platform graphics/window libraries. | [Irrlicht](../Projects/Irrlicht/CMakeLists.txt) |
| `System` | System/thread support. Links to `ThirdParty` and `pthread` only when `NOT MSVC AND NOT BUILD_ANDROID AND NOT BUILD_EMSCRIPTEN`. | [System](../Projects/Skylicht/System/CMakeLists.txt) |
| `Audio` | Optional sound library. Links to `System` and `ThirdParty`, with platform audio dependencies. It does not link back to `Engine`. | [Audio](../Projects/Skylicht/Audio/CMakeLists.txt) |
| `Engine` | Skylicht runtime: scenes, GameObjects, entities, rendering, materials, animation, and related core features. Links to `Irrlicht`, `System`, and optionally `Audio`. | [Engine](../Projects/Skylicht/Engine/CMakeLists.txt) |
| `Client` | Application framework layer and aggregation point for enabled feature modules. Links to `Engine` and selected optional libraries. | [Client](../Projects/Skylicht/Client/CMakeLists.txt) |

For example, [SampleHelloWorld](../Samples/HelloWorld/CMakeLists.txt) links to `Client` (plus Android `log` where applicable), and separately to `Imgui` and `SpineRuntimes` when enabled. Its access to the core engine follows the `Client -> Engine -> Irrlicht -> ThirdParty` chain.

## 3. Optional Skylicht modules

The options below are declared with default `ON` in `SkylichtConfig.cmake`. Actual availability also depends on platform settings and dependencies. These switches are not a guarantee that every arbitrary combination is valid; for example, `Network` links to `CryptoLib`, so disabling crypto while keeping networking requires checking that dependency.

| Target | Build option | Direct library dependencies declared by the module |
| --- | --- | --- |
| [Components](../Projects/Skylicht/Components/CMakeLists.txt) | `BUILD_SKYLICHT_COMPONENTS` | `Engine`, `System` |
| [Collision](../Projects/Skylicht/Collision/CMakeLists.txt) | `BUILD_SKYLICHT_COLLISION` | `Engine`, `System` |
| [Lightmapper](../Projects/Skylicht/Lightmapper/CMakeLists.txt) | `BUILD_SKYLICHT_LIGHMAPPER` | `Engine` |
| [UserInterface](../Projects/Skylicht/UserInterface/CMakeLists.txt) | `BUILD_SKYLICHT_UI` | `Engine` |
| [Graph](../Projects/Skylicht/Graph/CMakeLists.txt) | `BUILD_SKYLICHT_GRAPH` | `Engine` |
| [Physics](../Projects/Skylicht/Physics/CMakeLists.txt) | `BUILD_SKYLICHT_PHYSIC` | `Engine`, `System`; `Components` when enabled; Bullet targets when enabled. These links use `PRIVATE`. |
| [Audio](../Projects/Skylicht/Audio/CMakeLists.txt) | `BUILD_SKYLICHT_AUDIO` | `System`, `ThirdParty`, and platform libraries |
| [CryptoLib](../Projects/Skylicht/Crypto/CMakeLists.txt) | `BUILD_SKYLICHT_CRYPTO` | No `target_link_libraries` declaration; always built as `STATIC` |
| [Network](../Projects/Skylicht/Network/CMakeLists.txt) | `BUILD_SKYLICHT_NETWORK` | `Engine`, `System`, `CryptoLib`, `ThirdParty`; also `ws2_32` on MSVC/Cygwin/MinGW |

Keep the existing option spellings, including `LIGHMAPPER` and `PHYSIC`, in configuration commands.

`Client` conditionally links to `Components`, `Collision`, `Physics`, `Lightmapper`, `UserInterface`, `Network`, and `Graph` under their respective switches. Audio reaches it through `Engine`.

`Physics` uses the separate [Bullet project](../Projects/Bullet3/CMakeLists.txt) when `BUILD_BULLET_PHYSIC_LIB` is enabled. Its direct Bullet links are `LinearMath`, `Bullet3Common`, `BulletCollision`, `BulletDynamics`, `BulletInverseDynamics`, and `BulletSoftBody`. `BUILD_BULLET3` adds `Bullet3Collision`, `Bullet3Dynamics`, `Bullet3Geometry`, `Bullet3OpenCL`, and `Bullet2FileLoader`. Bullet is not compiled into the `ThirdParty` target.

## 4. Third-party sources, SDKs, and platform libraries

`ThirdParty` is a concrete CMake target, not a name for every external dependency in the repository. Its source lists include `aesGladman`, `bzip2`, `json`, `jpeglib`, `libpng`, `lzma`, and `zlib`. Additional sources depend on configuration:

- `BUILD_FREETYPE` adds FreeType sources.
- `BUILD_SKYLICHT_AUDIO` adds libmpg123 sources.
- `BUILD_CURL` adds curl sources. The root enables curl for networking on native platforms and disables it for Emscripten.
- When `BUILD_OPENSSL` is enabled, `ThirdParty` links SSL libraries, normally from the BoringSSL SDK under `Projects/ThirdPartySDK/boringssl`. MSVC selects libraries by architecture, configuration, and `/MD` or `/MT` runtime. The non-MSVC `USE_SYSTEM_OPENSSL` branch uses `OpenSSL::SSL` and `OpenSSL::Crypto` targets, which must already be provided by the build configuration.

`Projects/ThirdPartySDK` contains SDK headers and binaries referenced by build rules; it is not itself an `add_library(ThirdPartySDK ...)` target. Likewise, SDL and ANGLE integration is handled by platform-specific rules rather than being folded into `ThirdParty`.

Examples of external link dependencies are Windows `opengl32`/Direct3D libraries, Linux `GL` and `X11`, Android `GLESv3`, and Apple frameworks in Irrlicht. Audio adds Linux `openal`, Android `OpenSLES`, macOS audio frameworks, or Windows `Winmm`; some platforms also link `atomic`. Consult the platform branches in the linked CMake files for the complete list.

## 5. Editor and integration libraries

`Assets/Editor`, `Projects/EditorGUI`, and `Projects/Editor` belong to the editor tooling, separate from the core engine runtime:

- [Assets/Editor](../Assets/Editor) contains editor assets, including fonts, GUI resources, icons, and textures. It is an asset directory, not a CMake library target.
- [Projects/EditorGUI](../Projects/EditorGUI) contains the editor GUI library source and builds the `EditorGUI` target.
- [Projects/Editor](../Projects/Editor) contains the editor application source and builds `SkylichtEditor`.

The editor targets consume engine libraries. The core runtime targets do not link to `EditorGUI` or `SkylichtEditor`. Their presence in this build overview explains editor integration rather than making them part of the core runtime. `Imgui` and `SpineRuntimes` below are separate optional integrations, also usable by applications.

| Target | Condition | Direct engine dependencies |
| --- | --- | --- |
| [Imgui](../Projects/Imgui/CMakeLists.txt) | `BUILD_IMGUI` | `Engine`, `Irrlicht` |
| [SpineRuntimes](../Projects/SpineCpp/CMakeLists.txt) | `BUILD_SPINE_RUNTIMES` | `Engine` |
| [EditorGUI](../Projects/EditorGUI/CMakeLists.txt) | `BUILD_EDITOR_GUI_LIB` | `Engine`, `Irrlicht` |
| [SkylichtEditor](../Projects/Editor/CMakeLists.txt) | `NOT INSTALL_LIBS`, `BUILD_EDITOR_TOOL`, and `BUILD_EDITOR_GUI_LIB` | `Client`, `EditorGUI`; optional `CryptoLib` under networking and `Imgui`; additional platform links |

`EditorGUI` and `Imgui` are separate libraries. Neither is the `UserInterface` module. Platform configuration disables editor targets for Android, iOS, Emscripten, and Windows Store; the root also disables them for Cygwin and MinGW.

## 6. Asset scope

Asset directories are separate from the CMake library targets:

- [Assets/BuiltIn](../Assets/BuiltIn) contains shared assets used by the engine and application projects.
- [Assets/Editor](../Assets/Editor) contains assets for editor tooling.
- The other folders under `Assets` contain assets specific to samples. They are not shared engine assets or requirements for every application.

## 7. Static/shared builds and installed SDKs

The root defaults `BUILD_SHARED_LIBS` to `OFF` and maps it to `ENGINE_SHARED_OR_STATIC_LIB`. Most engine targets use that variable; `CryptoLib` explicitly remains static. Static builds also define `_IRR_STATIC_LIB_` and `_SKYLICHT_STATIC_LIB_`.

With `INSTALL_LIBS=ON`, module install rules export targets under the `Skylicht::` namespace, such as `Skylicht::Engine` and `Skylicht::Client`. The root installs into `InstallLibs`, with platform, architecture, and static/shared path variations. It skips editor executable, sample, and unit-test registration in this mode. See [Setup.md](Setup.md) for consuming the installed SDK.

The in-tree build uses many directory-level `include_directories(...)` calls. A header search path does not establish a link dependency; check both include paths and `target_link_libraries(...)` when integrating a module. Preserve target dependency information when consuming exported targets, particularly for static builds where downstream link steps still need dependency archives. A `PRIVATE` link should not be interpreted as proof that a static dependency can be omitted from the final application link.

When updating this guide, recheck the root configuration and each module's CMake file. Build options, platform branches, and exported dependencies may change independently of the runtime architecture.
