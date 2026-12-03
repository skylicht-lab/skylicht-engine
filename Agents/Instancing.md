# Mesh instancing

Instancing renders repeated geometry using shared mesh resources and buffers of instance transforms, lighting, and material parameters. This guide follows the Instancing sample and the static scenery setup in BoidSystem:

| Sample | Main technique | What to study |
| --- | --- | --- |
| [Instancing](../Samples/Instancing/Source/CViewInit.cpp) | `CRenderMesh::enableInstancing(true)` and instanced primitives | Repeated wind turbines, independently rotating blades, ground tiles, and LOD |
| [BoidSystem](../Samples/BoidSystem/Source/CViewInit.cpp) | `CRenderMeshInstancing` for scenery | Entity-based spawning and shared instance buffers |

The snippets are integration examples using the `Skylicht` namespace. Initialize the device, scene, zone, shaders, asset archives, and rendering loop first. See [Setup.md](Setup.md), [Architecture.md](Architecture.md), and [Components.md](Components.md).

## 1. What instancing changes

For compatible render data, the engine batches instance information and submits instanced draws instead of issuing an independent draw for every copy. Instances can have different transforms and supported material parameters while sharing geometry.

There are two separate choices:

- **Rendering:** whether repeated meshes use instanced draws.
- **Object structure:** whether each copy has a GameObject or is an entity managed by a shared component.

The wind turbine sample keeps GameObjects and their component callbacks. The BoidSystem scenery uses an owner GameObject and spawns entities for repeated meshes. This also reduces the need for per-copy GameObjects and component updates.

Instancing does not combine an entire scene into one draw call. Different meshes, mesh buffers, materials, shaders, LODs, and render passes can require separate batches. Shadows add rendering work too. CPU simulation, culling, instance-buffer uploads, vertex processing, and pixel shading still have costs.

## 2. Shader support: reference the instancing shader

**A regular material shader must declare a reference to its corresponding instancing shader for the mesh's vertex type. Calling `enableInstancing(true)` alone does not add shader support.** In this checkout, that ShaderInstancing reference is expressed with the XML `<instancing>` tag.

For example, [ToonShadow.xml](../Assets/BuiltIn/Shader/Toon/ToonShadow.xml) declares:

```xml
<instancing vertex="tangents"
            shader="ToonShadowInstancing"
            instancingVertex="tangents_sg"/>
<dependent shader="ToonShadowInstancing.xml"/>
```

Place these declarations inside the regular shader's `<shaderConfig>` alongside its other configuration. The referenced implementation is [ToonShadowInstancing.xml](../Assets/BuiltIn/Shader/Toon/ToonShadowInstancing.xml).

| Attribute/tag | Meaning |
| --- | --- |
| `vertex="tangents"` | The source mesh vertex type for which this mapping applies |
| `shader="ToonShadowInstancing"` | The target shader's registered `shaderConfig` name |
| `instancingVertex="tangents_sg"` | The instancing layout used for batching instance parameters |
| `<dependent shader="ToonShadowInstancing.xml"/>` | Load the target shader XML through the shader dependency mechanism |

The `shader` attribute references a shader name; the dependency uses an XML path. The target must be loaded, either as a dependency or explicitly before it is needed. The layout must match the instancing implementation and shader inputs.

Some shaders support multiple source layouts. [Deferred/Color.xml](../Assets/BuiltIn/Shader/SpecularGlossiness/Deferred/Color.xml) contains both:

```xml
<instancing vertex="standard" shader="ColorInstancing" instancingVertex="standard_sg"/>
<instancing vertex="tangents" shader="ColorInstancingTangent" instancingVertex="tangents_sg"/>
<dependent shader="ColorInstancing.xml"/>
<dependent shader="ColorInstancingTangent.xml"/>
```

The engine parses these mappings in [CShader.cpp](../Projects/Skylicht/Engine/Material/Shader/CShader.cpp). For a custom shader, provide the instancing vertex program, matching buffer layout, material parameter mapping, and compatible render passes. An XML reference alone cannot convert a regular vertex program into an instanced one. See [MaterialShader.md](MaterialShader.md) for shader authoring.

## 3. GameObject-based mesh instancing: wind turbines

In [Samples/Instancing](../Samples/Instancing/Source/CViewInit.cpp), the same turbine and blade prefabs and material arrays are loaded once and reused across a 40 by 40 grid. The sample also creates 1,600 ground tiles. The number of render entities depends on the model's render nodes and LODs.

For an individual turbine, the setup is:

```cpp
// prefab and materials were loaded once before the spawn loop.
CGameObject* turbine = zone->createEmptyObject();
turbine->setStatic(true);

CRenderMesh* renderer = turbine->addComponent<CRenderMesh>();
renderer->enableOptimizeForRender(true);
renderer->initFromPrefab(prefab);
renderer->initMaterial(materials);
renderer->enableInstancing(true);
renderer->enableInstancingMaterialForEntity(true);

CIndirectLighting* indirect = turbine->addComponent<CIndirectLighting>();
indirect->setIndirectLightingType(CIndirectLighting::AmbientColor);
indirect->setAmbientColor(SColor(255, 190, 220, 250));

turbine->addComponent<CLOD>();
turbine->getTransformEuler()->setPosition(core::vector3df(50.0f, 0.0f, 0.0f));
```

Set `enableOptimizeForRender(true)` before `initFromPrefab()`: the sample uses it to keep the render entities needed for drawing instead of reproducing the full model hierarchy. Use this when the application does not need that full hierarchy for its behavior.

`enableInstancing(true)` enables regular, non-skinned render meshes in `CRenderMesh`. It skips skinned meshes.

`enableInstancingMaterialForEntity(true)` creates `CInstancingMaterialData` on render entities for supported instance parameters. These records are separate from the GameObject's primary entity. They do not make arbitrary texture bindings or shader changes independent within a single batch; the instancing layout determines what can vary.

### Moving blades and LOD

The blades are separate GameObjects. Their transform is attached to the turbine entity using `attachTransform(turbine->getEntity())`, then given a local offset and a `CRotateComponent`. The base is static, while the blades keep updating their rotation. Instanced objects can move; marking an object static is a separate choice and should match how it is used.

`CLOD` is added after the renderer is initialized. Its implementation searches render-node names for `lod0` through `lod4` and assigns distance ranges. Supply the corresponding model nodes; adding `CLOD` does not generate simplified meshes. This setup applies to the sample's `CRenderMesh` objects and should not be assumed to configure LOD automatically for the other instancing components.

### Primitive instances

The ground uses one `CPlane` component with many primitive entities:

```cpp
CGameObject* ground = zone->createEmptyObject();
CPlane* plane = ground->addComponent<CPlane>();
plane->removeAllEntities();
plane->setInstancing(true);
plane->setEnableNormalMap(true);
plane->setCustomMaterial(sandMaterial);

CEntity* tile = plane->addPrimitive(
    core::vector3df(0.0f, 0.0f, 0.0f),
    core::vector3df(),
    core::vector3df(50.0f, 1.0f, 50.0f));
CIndirectLightingData* light = GET_ENTITY_DATA(tile, CIndirectLightingData);
light->Type = CIndirectLightingData::AmbientColor;
light->Color = SColor(255, 190, 220, 250);
```

Here `sandMaterial` is a loaded material with suitable instancing support. Removing the initial primitive avoids leaving an unwanted default tile before populating the grid.

## 4. Entity-based static instancing: scenery

The BoidSystem sample uses `CRenderMeshInstancing` for ground tiles, border variants, and corners. One owner holds a base model and spawns repeated copies as entities, without allocating a GameObject for each copy.

```cpp
#include "RenderMesh/CRenderMeshInstancing.h"

// prefab and materials are valid, loaded scenery resources.
CGameObject* owner = zone->createEmptyObject();
CRenderMeshInstancing* instances = owner->addComponent<CRenderMeshInstancing>();
instances->initFromPrefab(prefab);
instances->initMaterial(materials);

for (int i = 0; i < 10; ++i)
{
    CEntity* entity = instances->spawn();
    CWorldTransformData* transform = GET_ENTITY_DATA(entity, CWorldTransformData);
    transform->Relative.setTranslation(core::vector3df(i * 8.0f, 0.0f, 0.0f));
    transform->Relative.setScale(core::vector3df(0.16f, 0.16f, 0.16f));
    transform->HasChanged = true;
}

owner->addComponent<CIndirectLighting>();
```

`spawn()` returns an instance root. For regular mesh instancing it also creates child render entities for the model's render parts. Therefore one returned entity does not necessarily mean one total entity or one draw call.

The transform is relative to the owner hierarchy. When modifying `Relative` directly after creation, set `HasChanged = true` so transform systems process it. For initial placement, `spawn(matrix)` is also available on `CRenderMeshInstancing`.

### Shared transform and material buffers

The samples also call:

```cpp
instances->applyShareTransformBuffer();
instances->applyShareMaterialBuffer();
```

These methods allow render parts to reuse instance buffers. They do not merge unrelated models or materials into a universal batch. `applyShareMaterialBuffer()` checks compatibility of the instancing handlers' base vertex descriptors and can return without enabling sharing when they differ.

Initialize the base render data before applying buffer sharing. Treat sharing as an optional optimization: verify it with your model structure, material layout, instance ordering, and culling behavior.

Source: [CRenderMeshInstancing.h](../Projects/Skylicht/Engine/RenderMesh/CRenderMeshInstancing.h) and [implementation](../Projects/Skylicht/Engine/RenderMesh/CRenderMeshInstancing.cpp).

## 5. Updates and ownership

After setup, the samples use the normal `scene->update()` and render-pipeline flow. The entity manager runs the registered transform, culling, and render systems.

The instancing component tracks its spawned entities through `CEntityHandler`. Use `instances->removeEntity(entity)` to remove a spawned root and its managed children, or `removeAllEntities()` to clear the spawned set. Do not directly `delete` entities. Stop systems/callbacks using entity pointers before removal, and discard stale pointers afterward.

Reinitializing a component from a prefab releases its previous managed data. Destroying the owner/component also releases its entities and component-owned buffers. Textures are registered through `CTextureManager`; scene/entity destruction and texture-package cleanup are separate lifetimes. Keep textures, materials, and base render data valid while systems and instances reference them, and release their resources at an explicit transition boundary. See [FirstInit.md](FirstInit.md).

## 6. Validation and troubleshooting

- **Missing regular instances:** check the shader's `<instancing>` reference for the actual source vertex type, target shader loading, buffer layout, material initialization, and pipeline compatibility.
- **Unexpected draw count:** inspect render parts, materials, LODs, and shadow passes; verify that copies reuse compatible mesh resources.
- **Movement lag or stale transforms:** run movement before `CWorldTransformSystem` and set `HasChanged` after direct writes.
- **High CPU or GPU cost:** measure simulation, culling, buffer updates, draw calls, shadow passes, and GPU time separately. Compare buffer sharing enabled/disabled when investigating model-specific problems.

Use the linked samples as complete references for archive loading, lighting, camera setup, and rendering. The wind turbines illustrate retaining GameObject behavior while batching meshes; BoidSystem scenery illustrates sharing mesh resources while managing repeated copies as entities.
