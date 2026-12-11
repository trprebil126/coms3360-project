To earn a grade of at least C- in this course, your ray tracer must include this basic functionality:

- [x] A camera with configurable position, orientation, and field of view
- [x] Anti-aliasing
- [x] Ray/sphere intersections
- [x] Ray/triangle intersections
- [x] The ability to load textures (file format(s) of your choice; may use third-party libraries)
- [x] Textured spheres and triangles
- [x] The ability to load and render triangle meshes (file format(s) of your choice; may use third-party libraries for loading)
- [x] A spatial subdivision acceleration structure of your choice
- [x] Specular, diffuse, and dielectric materials (per first volume of Ray Tracing in One Weekend series)
- [x] Emissive materials (lights)
In addition, for a C- you must implement at least 25 points worth of features from the following list (these range from very easy to fairly complex, and the point values attemt to be proportional to difficulty):

- [ ] High dynamic range images: 10
- [x] Volume rendering (smoke, clouds, etc.): 10
- [x] Quads: 10
- [x] Quadrics: 15
- [ ] Spectral rendering: 30
- [ ] BRDF materials (Bi-directional reflectance distribution functions): 30
- [ ] Subsurface scattering (BSSRDFs): 30
- [x] Motion blur: 10
- [x] Defocus blur/depth of field: 10
- [x] Object instancing: 10
- [x] Perlin noise: 10
- [x] Cube maps: 15
- [x] Importance sampling: 15
- [x] Parallelization: 10
- [ ] Normal interpolation (smooth shading): 5
- [ ] Hybrid rendering with a GPU (OpenGL/DirectX + ray tracing): 20
- [ ] GPU acceleration (GPU computing w/ e.g., CUDA): 20
- [ ] Adaptive sampling: 15

The basic diffuse and metal materials are implemented, but the separate BRDF
feature needs clarification before counting it.