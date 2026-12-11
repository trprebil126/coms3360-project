# Ray tracer

Build from the repository root with a C++17 compiler:

```powershell
g++ -std=c++17 -O2 -pthread src\main.cpp -o raytracer.exe
cmd /c ".\raytracer.exe > render.ppm"
```

With `make` installed, `make` builds the renderer and `make clean` removes it.

Run from the repository root so the Earth scene can find `assets/earthmap.jpg`.
The image texture loader supports formats provided by stb_image and reports
an error if an image cannot be loaded.
The stb_image implementation is compiled in `src/main.cpp`; other programs that
load images must define `STB_IMAGE_IMPLEMENTATION` in exactly one source file
before including `texture.h`.

Choose a scene by number when the program starts. The menu and render progress
appear in the terminal while the image is saved to `render.ppm`. The menu
offers the snowman, bouncing spheres, cube-map, and Cornell scenes. Scene
definitions are in `src/scenes.h`, and the menu is in `src/main.cpp`.
Object transforms (`translate` and `rotate_y`) are defined in `src/hittable.h`.
The core camera, hittables, materials, textures, and PDFs follow the book series'
header-based organization. Project-specific features such as parallel rendering,
meshes, quadrics, and cube maps remain in their own headers.
The camera renders with one thread by default. Set `cam.thread_count` to a
positive number to render rows in parallel; the cube-map and Cornell scenes use
four threads. Threads share the scene, so custom objects and materials must be
safe to read concurrently. The finished image is buffered in memory and written
in row order. Random samples vary between renders and thread counts.

Triangles support arbitrary vertex positions and optional per-vertex UVs.
Their barycentric coordinates interpolate UVs for the existing texture
materials, and their bounds work with the BVH. The two-triangle Earth texture
scene based on the class example is available with `textured_triangles()`
(600 pixels wide and 100 samples per pixel).

`quadric_scene()` demonstrates an ellipsoid, cylinder, and paraboloid. Call it
from `main()` to try it. A `quadric` takes the ten coefficients of
`ax^2 + by^2 + cz^2 + dxy + exz + fyz + gx + hy + iz + j = 0`, a finite
bounding box, and a material. The scene uses `ellipsoid_coefficients`,
`cylinder_coefficients`, and `paraboloid_coefficients` as convenient ways
to create common equations. Ellipsoids are centered at the origin, cylinders
extend along Y, and the paraboloid uses `x^2 + z^2 = y`. The box clips the
surface and supports BVH
acceleration; clipping does not add end caps. Surface normals follow the
equation's gradient, and points with a zero gradient have no defined normal.
Quadrics currently use UV coordinates `(0, 0)` and cannot be sampled as lights.

`mesh_scene()` loads and renders `assets/pyramid.obj` with an image texture.
To try it, call `mesh_scene()` from `main()` instead of the current scene.
The simple OBJ loader supports `v` positions, two-coordinate `vt` texture
coordinates, and triangular `f` faces using `v` or `v/vt` indices, including
negative indices. It accepts comments and object/group names; other records,
including normals and material files, are not supported. Triangulate models
and export without normals or materials before loading. A single material is
provided by the scene, and the mesh uses a BVH.

The active `snowman_scene()` renders a snowman with a hat, carrot nose, scarf,
coal details, and twig arms. Its background includes volumetric clouds and
Perlin-textured rocks grouped in a BVH. The `cube_map_scene()`
demonstrates a cube-map background with a textured pyramid, checkerboard
ground, and metal, glass, and diffuse spheres.
The six small, colored sample images in `assets/cube_map` make the faces easy
to distinguish. Replace them with six matching square images for a detailed
environment. Pass filenames in +X, -X, +Y, -Y, +Z, -Z order to `cube_map`.
Images use the standard cube-map orientation: their right and up directions
are respectively (-Z,+Y), (+Z,+Y), (+X,-Z), (+X,+Z), (+X,+Y), and
(-X,+Y). The skybox is used when a ray misses the scene, including reflected
rays; it takes precedence over `background`. Without a skybox, the existing
background or gradient is used as before.

`cornell_scene()` is the third book's glass-sphere Cornell box with a metal
triangle added. Call it from `main()` to switch back. Its named `cornell_options`
select stratified
sampling, mixture sampling, both sampling targets, and the triangle.
For the original glass-sphere scene, set `add_triangle` to `false`
(600 pixels wide, 1000 requested samples per pixel, and maximum depth 50;
stratification uses 961 samples). It mixes material sampling with an equal
mixture of directions toward the glass sphere and the ceiling light.
When a pixel color contains NaN, its affected components are written as zero
and a warning is sent to the progress stream. Infinite colors remain errors.
For the sphere-only sampling comparison, set `sphere_sampling` and
`mixture_sampling` to `true`, and `sample_sphere_and_light` and `add_triangle`
to `false`. For the earlier light-and-material mixture, set
`mixture_sampling` to `true` and leave both sphere options and `add_triangle`
as `false`.
Sphere PDF sampling supports stationary spheres, including origins inside them;
moving spheres cannot be sampled with this time-independent interface.
Other book scenes remain available in
`src/scenes.h`. To use a comparison, call `cornell_box_baseline` from `main()`
with a fresh set of options. All options default to `false`; for
example, the stratified cosine comparison is:

```cpp
cornell_options options;
options.stratified_sampling = true;
cornell_box_baseline(options);
```

Call `cornell_box_baseline()` for the unstratified comparison, or also set
`uniform_sampling` to `true` for uniform surface sampling.
The camera defaults to
unstratified sampling; when `stratified_sampling` is enabled it uses
`floor(sqrt(samples_per_pixel))` squared samples, as in the book.
The previous light-only experiment samples the actual ceiling quad through a
hittable PDF; enable `stratified_sampling` and `hittable_light_sampling` on
fresh options. For the earlier hard-coded experiment, use
`light_only_sampling` instead of `hittable_light_sampling`.
As in the book, that mode's
light coordinates are hard-coded in the camera. The Cornell light emits only
from its front face, toward the room; lights in the older
scenes remain two-sided by default.
These light-only experiments miss paths not directed at that light, including
indirect illumination, and are not suitable for general scenes. Mixture sampling
is also opt-in: set `mixture_sampling` on the camera and pass the light to
`render`. Materials return a scatter record containing either a sampling PDF
or a ray that skips PDF sampling for specular bounces. The cosine comparison uses directions generated in an
orthonormal basis around each surface normal. For the book's uniform
hemispherical diffuse material experiment, also set `uniform_material` to
`true` on the uniform surface sampling options. Its scattering density is uniform, so
the material itself produces a different result.

Constant-density media use a closed, convex boundary, such
as a sphere or box, and an isotropic phase function. As in the book, the
second boundary intersection must be more than 0.0001 ray-parameter units
after the first, so very thin intersections can be missed.

The Earth texture is NASA's [Blue Marble land, ocean and sea ice image](https://assets.science.nasa.gov/dynamicimage/assets/science/esd/eo/content-feature/bluemarble/images/land_ocean_ice_2048.jpg),
credited to NASA Goddard Space Flight Center, Reto Stockli and Robert Simmon.
The loader uses [stb_image](https://github.com/nothings/stb), distributed under
the public domain or MIT license included in its header.

The first example from *Ray Tracing: The Rest of Your Life* estimates pi using
Monte Carlo sampling. Build and run it separately from the renderer:

```powershell
g++ -std=c++17 -O2 examples\pi.cpp -o pi.exe
.\pi.exe
```

The estimate varies between runs because the points are random.

The next version shows a running estimate, updated every 100,000 samples:

```powershell
g++ -std=c++17 -O2 examples\pi_convergence.cpp -o pi_convergence.exe
.\pi_convergence.exe
```

Press Ctrl+C to stop it.

The stratified example compares one million ordinary random samples with one
jittered sample in each cell of a 1000 by 1000 grid:

```powershell
g++ -std=c++17 -O2 examples\pi_stratified.cpp -o pi_stratified.exe
.\pi_stratified.exe
```
