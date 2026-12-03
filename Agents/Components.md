# Basic components in Skylicht Engine

This guide introduces the features and combinations of components commonly used in `Samples`. The C++ snippets are integration examples for an application that has already initialized the engine, shaders, and resources. They assume the `Skylicht` namespace and the corresponding includes used by the samples. See [Architecture.md](Architecture.md) for scenes, entities, and systems.

## 1. GameObjects and components

`CGameObject` represents an object in a scene; `CComponentSystem` adds data or behavior to that object. Cameras, characters, and effects are typically built by combining several components.

```cpp
CScene* scene = new CScene();
CZone* zone = scene->createZone();
CGameObject* object = zone->createEmptyObject();
CCamera* camera = object->addComponent<CCamera>();
object->addComponent<CEditorCamera>()->setMoveSpeed(2.0f);

CCamera* sameCamera = object->getComponent<CCamera>();
```

`addComponent<T>()` creates a new instance, assigns its owner, and immediately calls `initComponent()`. It does not retrieve an existing component. `getComponent<T>()` returns the first component matching a `dynamic_cast`, or `NULL`, so a component can also be retrieved through a base class. The GameObject owns its components; do not `delete` pointers returned by `addComponent()`.

Common APIs:

| API | Purpose |
| --- | --- |
| `addComponent<T>()` | Add and initialize a component |
| `getComponent<T>()` | Find a component on the same GameObject |
| `removeComponent<T>()` / `removeComponent(pointer)` | Remove a component; its previous pointer becomes invalid |
| `component->setEnable(bool)` | Enable or disable component behavior updates |
| `component->getGameObject()` | Retrieve the owner |
| `object->remove()` | Ask the container to remove the GameObject |

The effect of `setEnable(false)` depends on the component implementation. Do not assume it hides a renderer or removes an object from physics.

Sources: [CGameObject.h](../Projects/Skylicht/Engine/GameObject/CGameObject.h), [CComponentSystem.h](../Projects/Skylicht/Engine/Components/CComponentSystem.h).

## 2. Lifecycle and custom components

| Callback | Purpose |
| --- | --- |
| `initComponent()` | Initialize immediately when added to an object; other components may not exist yet |
| `startComponent()` | Complete setup after importing or cloning an object, often by finding collaborating components |
| `updateComponent()` | Update behavior while the object/component is enabled and being updated |
| `endUpdate()` | Perform work in the final update phase; enable end-update on the object when using this callback |
| `onEnable(bool)` | Handle changes to the enabled state |
| `onDestroy()` / destructor | Clean up resources and registrations managed by the component |

`addComponent<T>()` calls `initComponent()` but does not automatically call `startComponent()`. The scene importer and cloning paths invoke startup after constructing the object. When assembling an object at runtime, follow each component's initialization requirements and complete setup through its APIs. Do not assume the first update frame invokes startup, and do not call `initComponent()` again after `addComponent()`.

A simple runtime component, with rotation speed expressed in degrees per second:

```cpp
class CSpinComponent : public CComponentSystem
{
public:
    void initComponent() override {}

    void updateComponent() override
    {
        CTransformEuler* transform = m_gameObject->getTransformEuler();
        if (!transform)
            return;
        core::vector3df rotation = transform->getRotation();
        rotation.Y += 45.0f * getTimeStep() / 1000.0f;
        transform->setRotation(rotation);
    }
};

// object->addComponent<CSpinComponent>();
```

`getTimeStep()` uses milliseconds. [CRotateComponent.cpp](../Samples/Shader/Source/CRotateComponent.cpp) multiplies its speed directly by milliseconds; a speed in degrees per second requires division by `1000.0f`, as above. This example only uses `addComponent<T>()`. Creation by type name, scene serialization, and editor properties require additional type registration and serialization support following the engine's component implementations.

## 3. Transforms and cameras

`CTransformEuler` controls position, Euler rotation, and scale; `CTransformMatrix` works with matrices. Access the transform through the GameObject instead of adding multiple transforms to one object.

```cpp
CGameObject* object = zone->createEmptyObject();
object->getTransformEuler()->setPosition(core::vector3df(0.0f, 1.0f, 0.0f));
object->getTransformEuler()->setRotation(core::vector3df(0.0f, 90.0f, 0.0f));
```

Objects in containers have parent/child relationships, so distinguish relative transforms from world transforms. Physics can switch an object to a matrix transform and synchronize its world transform; see [Physics.md](Physics.md).

| Component | Feature | Sample |
| --- | --- | --- |
| `CCamera` | View/projection: perspective for 3D and `OrthoUI` for GUI | [TemplateEmpty](../Samples/TemplateEmpty/Source/CViewInit.cpp) |
| `CEditorCamera` | Camera controls for exploring a scene | [Audio](../Samples/Audio/Source/CViewInit.cpp) |
| `CFpsMoveCamera` | FPS-style camera movement | [TemplateEmpty](../Samples/TemplateEmpty/Source/CViewInit.cpp) |
| `C3rdCamera` | Third-person camera | [CharacterController](../Samples/CharacterController/Source/CViewInit.cpp) |

Adding `CCamera` does not automatically select it for rendering. The application must pass it to the pipeline or select it through SampleFW's `CContext`. See [Camera.md](Camera.md) for layers, projections, and camera composition.

## 4. Meshes, primitives, and materials

| Component | Feature |
| --- | --- |
| `CRenderMesh` | Create render entities from a model prefab and assign materials; supports static models and skinned meshes |
| `CCube`, `CSphere`, `CPlane`, `CCapsule` | Create basic geometry for scene construction and experiments |
| `CGridPlane` | Display a reference grid in test scenes |
| `CLOD` | Control visibility according to distance and LOD configuration; requires suitable assets and setup |

Model loading based on [Instancing](../Samples/Instancing/Source/CViewInit.cpp), with the sample's resources already mounted:

```cpp
CEntityPrefab* prefab = CMeshManager::getInstance()->loadModel(
    "SampleModels/WindTurbine/WindTurbine.fbx", NULL, true);
if (prefab)
{
    CGameObject* object = zone->createEmptyObject();
    CRenderMesh* renderer = object->addComponent<CRenderMesh>();
    renderer->initFromPrefab(prefab);
    // Assign materials with initMaterial(...) for the application's assets.
}
```

`CMeshManager`, `CMaterialManager`, and `CTextureManager` manage resources; they are not components. Materials and shaders define surface appearance, while renderers submit geometry to the rendering system. Adding a renderer does not create a collider. Instancing requires enabling the feature and preparing compatible data/materials; see the Instancing and SkinnedMeshInstancing samples and [MaterialShader.md](MaterialShader.md).

## 5. Lighting and environment

| Component | Feature | Sample |
| --- | --- | --- |
| `CDirectionalLight` | Directional lighting, such as sunlight; configure color, intensity, and transform orientation | [TemplateEmpty](../Samples/TemplateEmpty/Source/CViewInit.cpp) |
| `CPointLight` | A light source at a position, suitable for lamps in a scene | [InstancingPointLight](../Samples/InstancingPointLight/Source/CViewInit.cpp) |
| `CIndirectLighting` | Configure how an object receives indirect light, such as ambient color or SH9 | [Instancing](../Samples/Instancing/Source/CViewInit.cpp) |
| `CLightProbe` | Store lighting at a position for indirect illumination | [SkinnedMesh](../Samples/SkinnedMesh/Source/CViewInit.cpp) |
| `CReflectionProbe` | Load/provide environment reflection data | [Physics](../Samples/Physics/Source/CViewInit.cpp) |
| `CLightmap` | Attach lightmap data to a model | [Lightmap](../Samples/Lightmap/Source/CViewInit.cpp) |
| `CSkyDome`, `CSkySun` | Render a sky using the corresponding configuration | [TemplateEmpty](../Samples/TemplateEmpty/Source/CViewInit.cpp), [Physics](../Samples/Physics/Source/CViewInit.cpp) |

Probes and lightmaps require loaded or baked data. Adding their components does not perform the entire baking process. Shaders and the render pipeline must support the lighting configuration in use.

## 6. Animation, GUI, and effects

`CAnimationController` works with `CRenderMesh` to control skeletons and animation clips. In [SkinnedMesh](../Samples/SkinnedMesh/Source/CViewInit.cpp), the sequence is to load the prefab and materials, initialize the renderer, add the controller, call `createSkeleton()`, and then call `skeleton->setAnimation(clip, true)`. Load `clip` beforehand; `true` enables looping. [Animations](../Samples/Animations/Source/CViewInit.cpp) also demonstrates animation control and IK.

`CCanvas` is the root component for a user interface. Create GUI elements such as text and images through the canvas. These elements belong to the GUI tree and are not added with `GameObject::addComponent`. A GUI camera typically uses `CCamera::OrthoUI`, with rendering performed through `CGraphics2D`. See [GUI](../Samples/GUI) and [TemplateEmpty](../Samples/TemplateEmpty/Source/CViewInit.cpp).

`Particle::CParticleComponent` contains particle groups and effect configuration. [Particles](../Samples/Particles/Source/SampleParticles.cpp) demonstrates particle system construction; ParticlesExplosion, ParticlesMagicSkill, and ParticlesVortex show additional effect setups. See [ParticleEntityInstancing.md](ParticleEntityInstancing.md) for particles attached to entities.

[`CSprite`](../Projects/Skylicht/Components/SpriteDraw/CSprite.h), in the Components module, is the base class extended by the Audio sample to draw its helicopter sprite and billboard. `CTestSoundComponent` is specific to that sample and synchronizes the image and sound positions; see [Audio.md](Audio.md). Classes with a `C` prefix in a sample are not necessarily built-in engine components.

## 7. Choosing components for a task

| Task | Components to combine |
| --- | --- |
| Static object | Transform + primitive or `CRenderMesh` + materials + suitable lighting |
| Animated character | `CRenderMesh` + `CAnimationController` + skeleton/clip |
| Falling or pushable object | Renderer + collider + `Physics::CRigidbody` |
| Walking and jumping character | Renderer + collider + `Physics::CCharacterController` + application input |
| User interface | `CCanvas` + GUI element tree + UI camera |
| Sound attached to an object | A behavior component holding an emitter and updating its position, with an application-level listener |

Continue with [Audio.md](Audio.md), [Physics.md](Physics.md), and [SceneLoading.md](SceneLoading.md). These examples describe the APIs in this checkout; follow the sample links for complete initialization, assets, and render loops.
