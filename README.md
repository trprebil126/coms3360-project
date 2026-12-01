# Ray tracer

Build from the repository root with a C++17 compiler:

```powershell
g++ -std=c++17 -O2 src\main.cpp -o raytracer.exe
.\raytracer.exe > render.ppm
```

Run from the repository root so the Earth scene can find `assets/earthmap.jpg`.
The image texture loader supports formats provided by stb_image and reports
an error if an image cannot be loaded.
The stb_image implementation is compiled in `src/main.cpp`; other programs that
load images must define `STB_IMAGE_IMPLEMENTATION` in exactly one source file
before including `texture.h`.

Triangles support arbitrary vertex positions and optional per-vertex UVs.
Their barycentric coordinates interpolate UVs for the existing texture
materials, and their bounds work with the BVH. The active scene is
`textured_triangles()`, a two-triangle Earth texture scene based on the class
example (600 pixels wide and 100 samples per pixel).

The third book's glass-sphere Cornell box is available with
`cornell_box_baseline(true, false, false, false, false, true, false, true)`
(600 pixels wide, 1000 requested samples per pixel, and maximum depth 50;
stratification uses 961 samples). It mixes material sampling with an equal
mixture of directions toward the glass sphere and the ceiling light.
When a pixel color contains NaN, its affected components are written as zero
and a warning is sent to the progress stream. Infinite colors remain errors.
The sphere-only sampling comparison is available with
`cornell_box_baseline(true, false, false, false, false, true, true)`;
the previous light-and-material mixture is available with
`cornell_box_baseline(true, false, false, false, false, true)`.
Sphere PDF sampling supports stationary spheres, including origins inside them;
moving spheres cannot be sampled with this time-independent interface.
Other book scenes remain available in
`src/main.cpp`. Set `cornell_box_baseline(false)`
in `main()` to render the unstratified comparison, or
`cornell_box_baseline(true, false)` for cosine-weighted Lambertian sampling, or
`cornell_box_baseline(true, true)` for uniformly sampled Lambertian surfaces.
The camera defaults to
unstratified sampling; when `stratified_sampling` is enabled it uses
`floor(sqrt(samples_per_pixel))` squared samples, as in the book.
The previous light-only experiment samples the actual ceiling quad through a
hittable PDF; use `cornell_box_baseline(true, false, false, false, true)`.
The earlier hard-coded light-only experiment is available with
`cornell_box_baseline(true, false, false, true)`. As in the book, that mode's
light coordinates are hard-coded in the camera. The Cornell light emits only
from its front face, toward the room; lights in the older
scenes remain two-sided by default.
These light-only experiments miss paths not directed at that light, including
indirect illumination, and are not suitable for general scenes. Mixture sampling
is also opt-in: set `mixture_sampling` on the camera and pass the light to
`render`. Materials return a scatter record containing either a sampling PDF
or a ray that skips PDF sampling for specular bounces. The cosine comparison uses directions generated in an
orthonormal basis around each surface normal. For the book's uniform
hemispherical diffuse material experiment, use
`cornell_box_baseline(true, true, true)`. Its scattering density is uniform, so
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
