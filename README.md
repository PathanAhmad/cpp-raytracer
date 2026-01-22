# C++ Ray Tracer (XML scenes)

A small ray tracer written in **C++17** that renders **PNG** images from **XML scene descriptions**. This is the “Lab 3b” (advanced) version: reflections/refraction, textured materials, object/camera transforms, and more.

If you’re a recruiter: this project demonstrates **C++**, **linear algebra**, **geometry/intersections**, **recursive ray tracing**, and practical **asset parsing** (XML + OBJ + image loading).

*Origin:* built as part of a Foundations of Computer Graphics course assignment, then iterated on for completeness/readability.

## Features

- **Core ray tracing**
  - Spheres + triangle meshes (OBJ)
  - Phong shading (ambient/diffuse/specular)
  - Hard shadows + **soft shadows** (area lights via point lights with a radius)
  - Recursive **reflection** and **refraction** (Fresnel + total internal reflection)
- **Materials**
  - Solid colors and **image textures** (bilinear filtering)
  - **Bump mapping**
- **Camera & sampling**
  - Position / look-at / up
  - **Supersampling anti-aliasing**
  - (Optional) depth of field via aperture/focal distance (supported by parser)
- **Scene format**
  - XML parsing via TinyXML2
  - Assets (OBJ, PNG) live under `scenes/`

## Quick start

### Build (CMake)

```bash
cmake -S . -B build
cmake --build build --config Release
```

### Run

```bash
# General usage
build/Release/raytracer.exe <path_to_scene.xml> <output_image.png>

# Example renders (from repo root)
build/Release/raytracer.exe scenes/example1.xml output/example1.png
build/Release/raytracer.exe scenes/example6.xml output/example6.png
build/Release/raytracer.exe scenes/example9.xml output/example9.png
```

## Implemented feature checklist

- **T1 — Triangle mesh raycasting**: `scenes/example4.xml`
- **T2 — Basic reflection**: `scenes/example5.xml`
- **T3 — Basic refraction**: `scenes/example6.xml`
- **T4 — Triangle texture mapping**: `scenes/example6.xml`
- **T5 — Camera transformations**: `scenes/example7.xml`
- **T6 — Sphere texture mapping**: `scenes/example8.xml`
- **T7 — Object transformations**: `scenes/example9.xml`

**Effects**
- **EF1 — Bump mapping**
- **EF3 — Anti-aliased textures** (bilinear sampling)
- **EF6 — Area lights & soft shadows**
- **EF8 — Spot light sources**

**Bonus**
- **B6 — Supersampling antialiasing**

## Repository layout

```text
Lab3b_Ahmad_Pathan_12446680/
├── src/          # Ray tracer implementation
├── scenes/       # XML scenes + OBJ models + texture images
├── output/       # Output PNGs (generated)
├── third_party/  # TinyXML2 + stb_image / stb_image_write
└── CMakeLists.txt
```

## Notes / limitations

- This is a learning project (course lab), not a production renderer.
- Rendering high-res scenes (e.g. `example9.xml` at 2048×2048) can take a while without acceleration structures (no BVH).

## Third-party libraries

- **TinyXML2** (XML parsing)
- **stb_image / stb_image_write** (image load/save)
