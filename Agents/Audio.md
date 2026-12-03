# Audio in Skylicht Engine

The Audio subsystem plays background music, sound effects, and positional 3D sound. This guide is based on [Samples/Audio](../Samples/Audio/Source/CViewDemo.cpp) and the [CAudioEngine](../Projects/Skylicht/Audio/Engine/CAudioEngine.h) and [CAudioEmitter](../Projects/Skylicht/Audio/Engine/CAudioEmitter.h) implementations.

## 1. Main types and requirements

| Type | Role |
| --- | --- |
| `Audio::CAudioEngine` | Singleton managing the driver, emitters, listener, and streams |
| `Audio::CAudioEmitter` | A sound source with playback, pause, stop, loop, gain, pitch, and position controls |
| Listener | The listener's position and orientation, usually taken from a camera |
| `CZipAudioStreamFactory` | Allow Audio to read resources through the engine's filesystem/archive layer |

Audio is a separate subsystem; `CAudioEmitter` does not inherit from `CComponentSystem`. A custom component can hold an emitter to attach sound to a GameObject. Enable `BUILD_SKYLICHT_AUDIO` in CMake and include `SkylichtAudio.h`. The sample uses MP3 and WAV; actual decoder support also depends on the build configuration and file encoding.

## 2. Initialization and separate audio bundles

Initialize Audio at the application level or through an owner with a clear lifetime. Prepare file access before starting playback. The packaging requirement below follows [FirstInit.md: Audio needs its own file-access lifetime](FirstInit.md#audio-needs-its-own-file-access-lifetime).

### Keep audio separate from other asset bundles

**Package audio assets in a dedicated bundle, such as `Audio.zip`, separate from bundles used by scene, texture, model, and UI loaders. Give that audio bundle an independent underlying file handle.**

Audio reads file information and sound data on its own thread, independently of the main/render thread. Concurrent seek/read operations through a shared underlying file handle can race and corrupt reads while other assets load. Different bundle names alone do not provide isolation if their archive readers still share the same handle.

For example, an application can organize its archives as follows:

| Bundle | Contents and access |
| --- | --- |
| `Audio.zip` | Music and sound effects, accessed through an independent file handle |
| `UI.zip` | GUI layouts, fonts, and interface textures |
| `World.zip` | Scenes, models, materials, and world textures |

These filenames are illustrative. Keep audio paths unique across mounted archives so resource lookup selects the intended audio archive. The playback snippets below retain the sample's paths, such as `SampleAudio/helicopter_loop.wav`; preserve those internal paths when placing the files in a dedicated bundle.

### Android packaging and archive lifetime

On Android, archive entries inside the same APK can share an underlying file handle. Putting `Audio.zip` inside that APK alone may still leave concurrent seek/read operations sharing a handle. A suitable preparation sequence is:

1. Copy `Audio.zip` from the APK to application storage.
2. Finish the copy and close its writer.
3. Mount the external ZIP and ensure resource lookup selects it.
4. Only then start audio readers and playback.

Use application-defined version or integrity metadata to determine when the installed copy needs replacement. On platforms where the installed audio archive can be opened independently, mount it directly. Handle preparation failures before starting readers, with an explicit retry or sound-disabled path.

Keep the audio archive mounted and its file access valid for as long as audio readers use it. Stop and release those readers before replacing or unmounting the archive, including during application updates and scene transitions. A texture/material resource package label does not isolate archive handles or manage audio-reader lifetime.

### Register ZIP access

Mount the prepared audio archive through the engine filesystem before playing files from it, then register the stream factory as in the sample:

```cpp
#include "SkylichtAudio.h"
#include "AudioStream/CZipAudioStreamFactory.h"

Audio::initSkylichtAudio();
Audio::CAudioEngine* engine = Audio::CAudioEngine::getSoundEngine();
CZipAudioStreamFactory* factory = new CZipAudioStreamFactory();
engine->registerStreamFactory(factory);
```

Retain `factory` so it can be unregistered and released at shutdown. Playback paths refer to resources inside the archive, for example `SampleAudio/helicopter_loop.wav`. See [CViewInit.cpp](../Samples/Audio/Source/CViewInit.cpp) for the sample's bundle mounting flow, and apply the separate-bundle and independent-handle requirements above when packaging your application.

## 3. Playing music and sound effects

```cpp
Audio::CAudioEmitter* music = engine->createAudioEmitter(
    "SampleAudio/file_example_MP3_5MG.mp3", false);
if (music)
{
    music->setLoop(true);
    music->setGain(0.5f);
    music->play();
}

Audio::CAudioEmitter* sound = engine->createAudioEmitter(
    "SampleAudio/helicopter_loop.wav", true);
if (sound)
{
    sound->setRollOff(20.0f);
    sound->setPosition(0.0f, 0.0f, 0.0f);
    sound->setLoop(true);
    sound->play();
}
```

The second argument of `createAudioEmitter(filename, cache)` controls **caching file data in memory**. The sample uses `false` for music and `true` for the looping effect. Caching helps with frequently reused sounds but increases memory use; this argument does not select 2D or 3D playback. Emitters are initialized and updated through the Audio engine, so a non-`NULL` pointer does not guarantee successful decoding and playback.

| API | Meaning |
| --- | --- |
| `play()` | Play from the beginning by default (`fromBegin = true`) |
| `pause()` / `play(false)` | Pause / resume without requesting a rewind |
| `stop()` | Stop playback |
| `setLoop(bool)` | Enable or disable looping |
| `setGain(float)` | Volume; the API clamps to 0–4, while the sample UI uses 0–1 |
| `setPitch(float)` | Playback speed/pitch, clamped to 0.25–4 |
| `seek(float)` / `getCurrentTime()` | Playback position in milliseconds |
| `playWithFade(gain, time)` | Start playback with a fade-in to the requested gain |
| `stopWithFade(time)` | Stop with a fade-out; time is in milliseconds |
| `isPlaying()` / `getState()` | Inspect playback state |

For example, `sound->stopWithFade(1000.0f)` requests a one-second fade-out. Keep the emitter alive during the fade so it can complete.

## 4. 3D sound and the listener

`CAudioEmitter::setPosition(x, y, z)` enables 3D sound in the current implementation. Background music that never calls this method retains the default non-positional mode.

Update the listener each frame after updating the camera:

```cpp
CGameObject* cameraObject = camera->getGameObject();
core::vector3df p = cameraObject->getPosition();
core::vector3df up = cameraObject->getUp();
core::vector3df front = cameraObject->getFront();
engine->setListener(p.X, p.Y, p.Z,
    up.X, up.Y, up.Z, front.X, front.Y, front.Z);
```

In a component attached to the sound-emitting object:

```cpp
// m_sound is a valid emitter; update after the object's position changes.
if (m_sound)
{
    core::vector3df p = m_gameObject->getPosition();
    m_sound->setPosition(p.X, p.Y, p.Z);
}
```

The source and listener must use the same world coordinate system. [CTestSoundComponent.cpp](../Samples/Audio/Source/CTestSoundComponent.cpp) demonstrates a helicopter moving in a circle while updating its emitter position.

`setRollOff()` controls the distance attenuation range. In the [CSoundSource.cpp](../Projects/Skylicht/Audio/Driver/CSoundSource.cpp) mixer, distance gain is calculated from `1 - distance / rollOff` and clamped to the valid range. A value of `20.0f` therefore does not mean attenuation starts at that distance. Check the result with your target driver/build when tuning audio.

## 5. Updates, pause, and ownership

The sample view updates the scene and listener; the Audio engine updates emitters through its thread/driver path depending on the build. `updateSkylichtAudio()` updates the driver and is already called by [CApplication.cpp](../Projects/Skylicht/Client/CApplication.cpp). Applications using the normal Client loop do not need an additional call in the view. A custom loop must maintain driver updates and the appropriate emitter update path for `USE_MULTITHREAD_UPDATE` and the selected driver.

`pauseEngine()` and `resumeEngine()` suspend and resume the subsystem. To pause a single track, use `pause()` and `play(false)`. [CViewDemo::onResume](../Samples/Audio/Source/CViewDemo.cpp) uses `play()` to restart tracks that are no longer playing; this can start them again from the beginning.

The engine manages emitters created through its factory APIs. When an owner no longer needs one, call `engine->destroyEmitter(sound)` and set the owner's pointer to `NULL`. Stop all components accessing it before destruction. Avoid destroying every emitter when closing a single effect or screen that shares the Audio engine with other users.

For complete shutdown, follow the sample's order:

```cpp
// Components using emitters have stopped accessing them.
engine->destroyAllEmitter();
engine->unRegisterStreamFactory(factory);
delete factory;
factory = NULL;
Audio::releaseSkylichtAudio();
// engine and all previous emitter pointers are now invalid.
```

If the application also creates `CAudioReader` instances, release them through their owning APIs before removing their archive. Only unmount or replace the audio bundle once all readers, emitters, and other stream users have stopped using it.

## 6. Troubleshooting silent or corrupted playback

- Check the Audio module, driver, mounted archive, and asset paths.
- Check gain, pause state, and initialization/decoder logs.
- For 3D sound, check the listener/source positions and roll-off; distant sources can have zero gain.
- Check whether an owner destroys an emitter too early or retains a pointer after shutdown.
- If playback fails while scenes or textures load, verify that audio uses a separate bundle with an independent underlying file handle, especially on Android. Check the external archive selection and mount lifetime against [FirstInit.md](FirstInit.md#audio-needs-its-own-file-access-lifetime).

Advanced `CAudioEngine` APIs include memory streams, online streams, raw PCM emitters, and `CAudioReader` for decoding without playback. The Audio sample focuses on file playback, volume controls, and a 3D source. Streaming APIs require additional application design for buffer ownership and data lifetime.
