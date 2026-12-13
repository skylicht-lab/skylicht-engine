# Built-in shaders

This guide introduces the main shader families in [Assets/BuiltIn/Shader](../Assets/BuiltIn/Shader), using one representative XML per family. It is not a complete shader inventory. Read [MaterialShader.md](MaterialShader.md) for loading materials and binding shader inputs.

## Pipelines and shader families

Forward / Forwarder shaders calculate surface lighting directly. Deferred geometry shaders (`deferred="true"` in XML) write a G-buffer, which the deferred pipeline lights in later passes. Choose a shader compatible with the application's render pipeline.

| Family | Representative shader | Pipeline | Main inputs and features |
| --- | --- | --- | --- |
| PBR | [PBR.xml](../Assets/BuiltIn/Shader/PBR/Forward/PBR.xml) | Forward | Metallic/roughness shading. Albedo, normal, packed RMA, and emissive textures; directional light, SH ambient, reflection probe, and built-in BRDF lookup. RMA packs **R = roughness, G = metalness, B = AO**. |
| SpecGloss | [SG.xml](../Assets/BuiltIn/Shader/SpecularGlossiness/Forward/SG.xml) | Forward | Diffuse, normal, and packed specular/glossiness textures (**R = specular strength, G = glossiness**); directional light, SH ambient, and reflection probe. |
| Mobile SpecGloss | [MobileSG.xml](../Assets/BuiltIn/Shader/Mobile/MobileSG.xml) | Forward | Simpler SpecGloss lighting with diffuse, normal, and packed specular/glossiness textures; directional light and SH ambient. The representative shader does not use a reflection probe. |
| Deferred SpecGloss | [SpecularGlossiness.xml](../Assets/BuiltIn/Shader/SpecularGlossiness/Deferred/SpecularGlossiness.xml) | Deferred | Diffuse, normal, and packed SpecGloss textures. Writes surface data to the G-buffer; lighting and indirect/lightmap composition belong to later pipeline passes. |
| Toon | [Toon.xml](../Assets/BuiltIn/Shader/Toon/Toon.xml) | Forward | Diffuse and ramp textures; directional light, SH ambient, and stylized shadow/specular controls. No material normal map is needed. |
| Effect | [VfxScrollUV1.xml](../Assets/BuiltIn/Shader/BasicVfx/VfxScrollUV1.xml) | Forward effect | A diffuse texture with animated UV scrolling. Uses effect parameters rather than surface lighting; no normal map, SH, or lightmap is needed. |

## Folder guide

Use this map to find shaders for a feature, then inspect a representative XML and the variants currently available in that folder. Paths are relative to `Assets/BuiltIn/Shader`.

| Folder | Suitable features / use cases | Typical inputs |
| --- | --- | --- |
| [Basic](../Assets/BuiltIn/Shader/Basic) | Basic draw and unlit rendering: vertex colors, textured geometry, simple alpha/additive blending, cutout, and color conversion. Suitable for simple visuals that do not need surface lighting. | Vertex color or diffuse texture/UVs; no SH, lightmap, or normal map for ordinary unlit draws. |
| [PBR/Forward](../Assets/BuiltIn/Shader/PBR/Forward) | Lit metallic/roughness materials, such as metal, plastic, and painted surfaces. Includes feature variants for baked lighting and reflection. | Albedo and packed RMA; normal/emissive where used, SH and reflection data, lightmap for baked variants. |
| [SpecularGlossiness/Forward](../Assets/BuiltIn/Shader/SpecularGlossiness/Forward) | Forward materials authored with specular strength and glossiness rather than metalness/roughness. | Diffuse, normal, packed SpecGloss, SH, and reflection probe, depending on the variant. |
| [SpecularGlossiness/Deferred](../Assets/BuiltIn/Shader/SpecularGlossiness/Deferred) | Geometry materials for a deferred scene; writes surface properties into the G-buffer. | Color/diffuse, normal, and material-property textures as selected; lighting is calculated later. |
| [SpecularGlossiness/Lighting](../Assets/BuiltIn/Shader/SpecularGlossiness/Lighting) | Deferred directional/local-light evaluation and lightmap composition. Used by the pipeline rather than assigned as ordinary mesh surface materials. | G-buffer, indirect/light buffers, and shadow or reflection inputs required by the pass. |
| [Mobile](../Assets/BuiltIn/Shader/Mobile) | Simpler forward SpecGloss lighting, with reduced-texture and optional AO, shadow, or emissive variants. | Diffuse and optional normal/SpecGloss textures, directional light, and SH. |
| [Toon](../Assets/BuiltIn/Shader/Toon) | Stylized/cartoon surface lighting with ramp-controlled shading and stylized specular. | Diffuse and ramp textures, directional light, SH; shadow data for receiving variants. |
| [Transparent](../Assets/BuiltIn/Shader/Transparent) | Unlit translucent or additive mesh surfaces, including skinned/instanced rendering paths where provided. | Diffuse texture, tint/alpha, and compatible mesh data. |
| [BasicVfx](../Assets/BuiltIn/Shader/BasicVfx) | Texture-based mesh effects, such as scrolling energy, beams, and layered moving patterns. | One or more diffuse textures, UVs, scroll/time parameters; additional UV sets where used. |
| [Particle](../Assets/BuiltIn/Shader/Particle) | Billboard, oriented, velocity-aligned, mesh, and trail effects for the particle system. Group renderers select materials/shader variants; `CParticleRenderer` submits group draws, while trails use `CParticleTrailRenderer`. | Particle renderer buffers, texture/color, camera or velocity data appropriate to the particle type. |
| [Noise](../Assets/BuiltIn/Shader/Noise) | Procedural noise, electric, burn, and similar animated effects. | Effect-specific offset, time, and color parameters; inspect the chosen shader for texture requirements. |
| [GUI](../Assets/BuiltIn/Shader/GUI) | Runtime UI effects, such as progress fills, moving shine, and glowing borders. | UI geometry/UVs, diffuse and effect textures, effect parameters. |
| [SkySun](../Assets/BuiltIn/Shader/SkySun) | Procedural sky and sun background rendering. | Sky/sun parameters and suitable sky geometry. |
| [Lightmap](../Assets/BuiltIn/Shader/Lightmap) | Baked/indirect lighting support and visualization, including texture, vertex-color, and SH input paths. | Lightmap texture/coordinates, vertex lighting, or SH according to the pass. |
| [BakeDirectional](../Assets/BuiltIn/Shader/BakeDirectional) | Baking lighting into textures and combining baked outputs. | Bake targets/UVs, light parameters, and normal/shadow data where used. |
| [ShadowDepthWrite](../Assets/BuiltIn/Shader/ShadowDepthWrite) | Generate shadow depth/distance for static, skinned, or instanced geometry. | Geometry and matching animation/instance data, light transforms. |
| [PostProcessing](../Assets/BuiltIn/Shader/PostProcessing) | Fullscreen exposure, bloom, filtering, luminance adaptation, and antialiasing. | Scene/render-target textures and post-effect parameters. |
| [Light](../Assets/BuiltIn/Shader/Light) | Shared local-light calculations and an emissive-color shader. | Light/shadow state for library code; color/intensity for emissive drawing. |
| [Empty](../Assets/BuiltIn/Shader/Empty) | Minimal shader definition/stages to inspect when starting a custom shader. | Diffuse texture, color, and UV-scale parameters. |

Some folders contain reusable shader code rather than material XML: `Shadow` supplies shadow sampling, `SHAmbient` evaluates SH ambient, `SSR` implements screen-space reflection helpers, and `TransformTexture` reads animation transforms. `Compute` contains an HLSL irradiance-SH compute shader. These support rendering features; they are not ordinary material shader choices.

### Particle shader integration

The `Particle` folder serves the particle system's renderer paths. Loading, shader selection, and drawing happen in different places:

| Responsibility | Code |
| --- | --- |
| Load shaders | [CShaderManager::initBasicShader()](../Projects/Skylicht/Engine/Material/Shader/CShaderManager.cpp) preloads a set of particle shaders. [CMaterial](../Projects/Skylicht/Engine/Material/CMaterial.cpp) loads a selected shader on demand if it is not cached. |
| Select group materials/shaders | [CQuadRenderer](../Projects/Skylicht/Components/ParticleSystem/Particles/Renderers/CQuadRenderer.cpp), [CMeshParticleRenderer](../Projects/Skylicht/Components/ParticleSystem/Particles/Renderers/CMeshParticleRenderer.cpp), and [CCPURenderer](../Projects/Skylicht/Components/ParticleSystem/Particles/Renderers/CCPURenderer.cpp) create materials and choose variants for their rendering modes. |
| Draw particle groups | [CParticleRenderer::renderGroup()](../Projects/Skylicht/Components/ParticleSystem/CParticleRenderer.cpp) binds the group's material, supplies particle orientation data, and submits the draw. |
| Draw trails | [CParticleTrail](../Projects/Skylicht/Components/ParticleSystem/Particles/CParticleTrail.cpp) creates the trail material; [CParticleTrailRenderer](../Projects/Skylicht/Components/ParticleSystem/CParticleTrailRenderer.cpp) submits trail draws. |

## Choosing features

Families may provide variants that remove textures or add shadows, lightmaps, transparency, skinning, or instancing. Check the current XML and referenced shader stages for available combinations rather than assuming every family supports every feature.

| Feature | What the application must provide |
| --- | --- |
| Normal mapping | A tangent-space normal texture and mesh normals/tangents/binormals. A variant without normal mapping still uses geometric normals for lighting. |
| SH ambient | Spherical Harmonics coefficients through engine indirect-lighting state (`SH_CONST`), not a material texture. See `CIndirectLighting` in [Components.md](Components.md). |
| Reflection | Scene reflection-probe data, or a rendered reflection target for a planar-reflection variant. |
| Lightmap | Baked lighting and compatible lightmap coordinates/layer data. Some shaders sample a texture array. See `CLightmap` and the [Lightmap sample](../Samples/Lightmap). |
| Shadows | A shadow-receiving variant and the pipeline's shadow map/matrices. Shadow casting uses separate depth passes. |
| Skinning / instancing | A compatible mesh vertex format and renderer animation/instance data. See [Instancing.md](Instancing.md). |

Assign material textures declared by the selected shader; engine resources such as SH, shadow maps, probes, and BRDF lookup textures use separate bindings. These shaders are shared runtime assets under `Assets/BuiltIn`, separate from `Assets/Editor`. For XML details, see the [shader reference](../Projects/Skylicht/Engine/Material/Shader/README.md).
