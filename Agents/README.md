# Skylicht application guides

Read these guides in order when creating an application with Skylicht Engine. Examples describe an independent application and require no private game repository, assets, or services.

| Order | Guide | Summary |
| --- | --- | --- |
| 1 | [Setup.md](Setup.md) | Create a standalone SDK consumer: project layout, CMake, platform entry points, assets, and optional editor integration. |
| 2 | [Libraries.md](Libraries.md) | Understand the CMake library graph: ThirdParty, Irrlicht, Skylicht modules, optional dependencies, platform libraries, and SDK exports. |
| 3 | [Architecture.md](Architecture.md) | Understand scene ownership, GameObjects and components, entity data, systems, and rendering responsibilities. |
| 4 | [FirstInit.md](FirstInit.md) | Present the first loading frame, initialize in stages, and manage resource packages across menu/world transitions. |
| 5 | [Components.md](Components.md) | Understand basic components, lifecycle, transforms, cameras, meshes, lighting, animation, GUI, and particles, with examples and sample links. |
| 6 | [Camera.md](Camera.md) | Set up 2D/3D cameras, filter objects with layers and masks, compose a transparent 3D preview into GUI, project world positions into 2D indicators, and blend gameplay cameras with a brain and tweens. |
| 7 | [Localize.md](Localize.md) | Load translations with public SampleFW CLocalize, bind GUI localization callbacks, refresh open screens, and select fonts for different languages. |
| 8 | [SceneLoading.md](SceneLoading.md) | Import .scene files across loading frames, find objects by layer, apply materials and runtime components, preload particles, and activate the prepared scene. |
| 9 | [CustomRenderSystem.md](CustomRenderSystem.md) | Create a custom render system: load materials, initialize quad and instance buffers, register the system, bind shader state, and submit transparent draws. |
| 10 | [ParticleEntityInstancing.md](ParticleEntityInstancing.md) | Use particle instancing for entity-attached icons and lightweight projectile/mesh objects: synchronize state, handle callbacks and swapped indices, defer spawning, and release UserData safely. |
| 11 | [MaterialShader.md](MaterialShader.md) | Author and load materials, clone runtime effects, switch shaders with UITexture mapping, bind uniforms, and generate predefined GLSL/HLSL variants with BuildShader.py. |
| 12 | [BuiltInShader.md](BuiltInShader.md) | Find shader folders by feature and understand Forward/Deferred families through representative shaders, with texture and lighting requirements. |
| 13 | [Audio.md](Audio.md) | Initialize Audio, isolate audio bundles and file handles, read ZIP assets, play music/effects, configure caching and 3D listeners, and manage emitter lifetimes. |
| 14 | [Physics.md](Physics.md) | Initialize Bullet Physics, configure colliders and rigidbodies, update simulation, apply forces, handle collisions, raycast, and control characters. |
| 15 | [Instancing.md](Instancing.md) | Configure shader instancing references, batch repeated meshes and primitives, spawn entity-based scenery, share instance buffers, and manage instance updates and ownership. |
| 16 | [GUI.md](GUI.md) | Build UI from imported layouts or C++ using GUI: text, buttons, lists/grids, text input, settings controls, progress, popup layers, motions, and safe cleanup. |
| 17 | [Utils.md](Utils.md) | Use runtime utilities for paths, strings/UTF-8, vector math, interpolation, colors, time, identifiers, and Excel CSV/XML exports, with examples and lifetime notes. |

Start with the [engine README](../README.md) for engine build requirements. Source links in these guides refer to this checkout; verify API behavior again when upgrading the engine. Code fragments illustrate integration points rather than complete applications.

## Debugging

- [CrashHandler.md](CrashHandler.md): Enable Windows crash logs with USE_CRASHHANDLER, package matching PDBs, and trace crashes from a standalone EXE. Includes a sample application layout with engine DLLs and matching PDBs.
