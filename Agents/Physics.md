# Physics in Skylicht Engine

This guide is based on [Samples/Physics](../Samples/Physics/Source/CViewInit.cpp), [Samples/CharacterController](../Samples/CharacterController/Source/CViewDemo.cpp), and the [Projects/Skylicht/Physics](../Projects/Skylicht/Physics) module. The module wraps Bullet for rigidbody simulation, collisions, raycasts, and character movement.

## 1. Main types

| Type | Role |
| --- | --- |
| `Physics::CPhysicsEngine` | Singleton managing the world, simulation updates, gravity, raycasts, and debugging |
| `Physics::CCollider` and subclasses | Define collision shapes |
| `Physics::CRigidbody` | A body with mass, forces, velocity, friction, and sleeping states |
| `Physics::CCharacterController` | Character movement: walking, slopes, jumping, and gravity |
| `Physics::ICollisionObject` | Common base for bodies/controllers, with filters and collision callbacks |

Colliders, bodies, and controllers are GameObject components. A renderer only provides visible geometry; add a collider and the corresponding body/controller to create an object in the physics world.

Enable `BUILD_SKYLICHT_PHYSIC` and `BUILD_BULLET_PHYSIC_LIB` in CMake. Bullet implementations are conditional on `USE_BULLET_PHYSIC_ENGINE`; without the backend, body initialization does not create an active simulation.

## 2. Initialization, updates, and shutdown

Following [SamplePhysics.cpp](../Samples/Physics/Source/SamplePhysics.cpp), create the singleton at the application level. Initialize the world before creating bodies:

```cpp
#include "PhysicsEngine/CPhysicsEngine.h"

Physics::CPhysicsEngine::createGetInstance();
Physics::CPhysicsEngine* physics = Physics::CPhysicsEngine::getInstance();
physics->initPhysics();
```

Each frame, [CViewDemo.cpp](../Samples/Physics/Source/CViewDemo.cpp) updates physics before the scene:

```cpp
float timestepSec = getTimeStep() / 1000.0f;
physics->updatePhysics(timestepSec);
scene->update();
```

`getTimeStep()` returns milliseconds; `updatePhysics()` takes seconds. Its second argument, `step`, is passed to Bullet's `stepSimulation` as the substep limit. It is not a duration or a guaranteed number of simulation steps. Choose a timestep/substep policy appropriate for your application's frame time variation.

At shutdown, release the scene and its bodies/controllers before calling `Physics::CPhysicsEngine::releaseInstance()`. Use `exitPhysics()` to release the world when managing its lifetime separately. Do not continue using bodies after their world has been released.

## 3. Choosing a collider

| Collider | Typical use |
| --- | --- |
| `CBoxCollider` | Boxes, crates, and roughly box-shaped objects |
| `CSphereCollider` | Balls and roughly spherical objects |
| `CCapsuleCollider` | Characters and capsule-shaped objects |
| `CCylinderCollider` | Cylindrical objects |
| `CStaticPlaneCollider` | An infinite plane for a test floor |
| `CConvexMeshCollider` | A convex collision shape built from a mesh |
| `CBvhMeshCollider` | Static environment meshes, with BVH-accelerated queries |

`CMeshCollider` is the base for colliders that obtain geometry from a mesh. For its level, the CharacterController sample uses `CBvhMeshCollider::setMeshSource(...)` with a non-dynamic body. Enabling dynamics alone does not make an environment BVH mesh suitable for a moving body; the collider also determines whether dynamics are supported.

Configure renderer and collider dimensions to match. Changing a material or scaling a child render object does not automatically modify the parent's collider. The Physics sample puts its scaled visual plane under a parent containing the plane collider.

## 4. Creating a floor and a dynamic box

The following snippets assume `zone` exists and the physics world has been initialized:

```cpp
#include "Collider/CStaticPlaneCollider.h"
#include "Collider/CBoxCollider.h"
#include "RigidBody/CRigidbody.h"

CGameObject* floor = zone->createEmptyObject();
floor->addComponent<Physics::CStaticPlaneCollider>();
Physics::CRigidbody* floorBody = floor->addComponent<Physics::CRigidbody>();
floorBody->setDynamic(false);
floorBody->initRigidbody();

CGameObject* box = zone->createEmptyObject();
box->addComponent<CCube>(); // Visual geometry; configure shaders/materials for the application.
box->addComponent<Physics::CBoxCollider>();
Physics::CRigidbody* body = box->addComponent<Physics::CRigidbody>();
body->setMass(1.0f);
body->setFriction(0.5f);
body->setRestitution(0.2f);
if (body->initRigidbody())
{
    body->setPosition(core::vector3df(0.0f, 5.0f, 0.0f));
    body->setRotation(core::vector3df(45.0f, 45.0f, 0.0f));
    body->syncTransform();
}
```

The order matters: add the collider, add the body, configure it, call `initRigidbody()`, and then set the initial state. The `initComponent()` call made when adding a body does not replace all backend initialization steps. The sample explicitly calls `initRigidbody()` after initializing the world.

`setDynamic(false)` creates a body with zero simulation mass. A sample comment calls this "kinematic", but the initialization implementation uses zero mass without automatically enabling Bullet's `CF_KINEMATIC_OBJECT` flag. Do not infer full kinematic platform behavior from this API alone.

## 5. Transforms, forces, and states

After `initRigidbody()`, the engine can switch the GameObject to `CTransformMatrix`, using a world transform synchronized from physics. For a simulated body, use `body->setPosition()` / `setRotation()` and `syncTransform()` when positioning or teleporting it, rather than continuing to write an Euler transform every frame.

| API | Purpose |
| --- | --- |
| `setMass()` | Set body mass |
| `setFriction()` | Set contact friction |
| `setRollingFriction()` / `setSpinningFriction()` | Set rolling / spinning friction |
| `setRestitution()` | Set bounciness |
| `applyForce(force, relativePosition)` | Apply force at an offset from the body's center |
| `setState(Activate)` | Wake the body |
| `getState()` | Inspect activation, sleep, or disabled state |

The raycast sample wakes a body and pushes it at the hit point. The position argument of `applyForce()` is an offset from the center, as used by the sample; do not pass the world hit point directly. To apply an upward force at the center:

```cpp
body->setState(Physics::CRigidbody::Activate);
body->applyForce(core::vector3df(0.0f, 100.0f, 0.0f),
    core::vector3df(0.0f, 0.0f, 0.0f));
```

The declared states are `Activate`, `Sleep`, `Alway`, and `Disable` (using the API's spelling). Forces and impulses have different meanings; see [CRigidbody.h](../Projects/Skylicht/Physics/RigidBody/CRigidbody.h) to choose an API for continuous or instantaneous effects.

## 6. Collision callbacks and filters

```cpp
body->OnCollision = [](Physics::ICollisionObject* a,
    Physics::ICollisionObject* b,
    Physics::SCollisionContactPoint* points, int count)
{
    if (count > 0)
    {
        core::vector3df hit = points[0].PositionWorldOnA;
        // Handle a gameplay event or copy the information needed later.
    }
};
```

Contacts contain `PositionWorldOnA`, `PositionWorldOnB`, and `NormalWorldOnB`. Callbacks are checked during physics updates and may occur over multiple frames while objects touch. They do not provide a complete enter/stay/exit event model. Track collision pairs in the application if enter/exit events are needed. Do not retain the contact array pointer after the callback; copy any data that must survive it.

`setCollisionGroupAndFilter(group, filter)` takes bitmasks identifying the object's group and the groups it can interact with. Both sides need compatible masks. Physics filters are independent of camera rendering layers/masks. Avoid deleting bodies directly inside a callback while physics is traversing its lists; queue the request and process it after the update. If a lambda captures an object, keep that object alive for as long as the callback can run.

## 7. Raycasts and object picking

```cpp
Physics::SClosestRaycastResult result;
if (physics->rayTest(ray.start, ray.end, result))
{
    if (result.Collider)
    {
        CGameObject* hitObject = result.Collider->getGameObject();
        // Select the object or handle an interaction.
    }
    if (result.Body && result.Body->isDynamic())
    {
        core::vector3df relativeHit = result.HitPointWorld - result.Body->getPosition();
        core::vector3df force = ray.getVector();
        force.normalize();
        result.Body->setState(Physics::CRigidbody::Activate);
        result.Body->applyForce(force * 100.0f, relativeHit);
    }
}
```

`ray` is a `core::line3df` in world space. The sample creates it from mouse coordinates using `CProjective::getViewRay(camera, x, y, width, height)`. `SClosestRaycastResult` returns the nearest hit; the overload taking `SAllRaycastResult` returns multiple hits. Read results only after `rayTest()` succeeds, and check the pointers you use.

## 8. Character controller

Following [CharacterController/CViewDemo.cpp](../Samples/CharacterController/Source/CViewDemo.cpp):

```cpp
#include "Collider/CCapsuleCollider.h"
#include "CharacterController/CCharacterController.h"

CGameObject* player = zone->createEmptyObject();
Physics::CCapsuleCollider* capsule = player->addComponent<Physics::CCapsuleCollider>();
capsule->setCapsule(0.5f, 1.2f);
Physics::CCharacterController* controller = player->addComponent<Physics::CCharacterController>();
if (controller->initCharacter(0.5f)) // The argument is stepHeight.
{
    controller->setPosition(core::vector3df(0.0f, 5.0f, 0.0f));
    controller->syncTransform();
}
```

The controller handles character movement; the sample's approach does not require a `CRigidbody` on the same character. Add rendering and application input separately. APIs include `setWalkDirection()`, `canJump()`, `onGround()`, `setJumpSpeed()`, `jump()`, `setStepHeight()`, and `setMaxSlope()`; the maximum slope is specified in radians.

In [CDirectionalInput.cpp](../Samples/CharacterController/Source/DirectionalInput/CDirectionalInput.cpp), the walking direction is normalized, then multiplied by elapsed time and speed before calling `setWalkDirection()`. The supplied value is displacement for an update step, so do not assume it takes a velocity vector in units per second:

```cpp
direction.normalize();
controller->setWalkDirection(direction * speed * (getTimeStep() / 1000.0f));
if (wantJump && controller->canJump())
{
    controller->setJumpSpeed(5.0f);
    controller->jump(core::vector3df());
}
```

`direction`, `speed`, and `wantJump` come from application input/gameplay. Submit movement commands before the physics step that should use them. The sample uses `C3rdCamera` to follow the character and a BVH collider for the level.

## 9. Debugging and troubleshooting

`enableDrawDebug()` and `debugDrawWorld()` support visualizing the physics world; integrate the debug drawing path into your application's rendering. If an object falls through the floor, does not fall, or appears misaligned, check that:

- The Bullet backend and physics world are initialized before the body.
- A collider exists, its shape supports the body type, and `initRigidbody()` succeeds.
- Physics updates run every frame with time expressed in seconds.
- The body's dynamic flag, mass, state, and filters are appropriate.
- Renderer/collider dimensions match and gameplay does not overwrite a transform controlled by physics.

[Samples/Collision](../Samples/Collision) demonstrates a separate geometry-query path in the engine; do not assume it is equivalent to Bullet rigidbody simulation. Start with Physics for dynamics and CharacterController for walking and jumping.
