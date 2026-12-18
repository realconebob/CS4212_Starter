# CS 4212: Graphics

This project uses CMake and vcpkg for managing C++ dependencies. It serves as a simple example to test your build setup before we get into more complicted code.

## Building

Just type `make` in the project root

```bash
make # builds with default config to buildVCPkg
make o3 # builds with optimizations enabled to buildO3
make all # builds every configuration of the project
make {c,clean} # removes current build folders
make {t,test} # builds default config and runs tests
make {ft,fast-test} # builds with optimizations and runs tests
```

## Running Tests

To run a test, the executable for each must first exist. Follow the build instructions above and they will be outputted to `<path/to/this source>/build{VCPkg,O3}/utests/`

Then, simply run the test: `./<path/to/this source>/build{VCPkg,O3}/utests/utest_<DESIRED_TEST>`

For example, to run the `VecX` tests, run:

```bash
# If the project has yet to be built
make

cd buildVCPkg
./utests/utest_VecX
```

## Running Test Snippets

Test snippets are essentially small example programs. They'll end up in `./<path/to/this source>/build{VCPkg,O3}/test_snippets`. These generally should output some file as a result

```bash
make o3
cd buildO3/test_snippets/
./{desired_test_snippet}
```

## Running All Tests

If you want to run all tests at once, unit test and test snippet, there are 2 make commands for you:

```bash
make t  # tests without compiler optimizations enabled
make ft # tests with compiler optimizations enabled
```

Both of these options will build the necessary version and then run the test suite. You should see something like this:

```text
$ make ft
Test project /path/to/source/dir/buildO3
      Start  1: Relative Diff
 1/34 Test  #1: Relative Diff .............................................   Passed    0.01 sec
      Start  2: Max, Min, Clamp
 2/34 Test  #2: Max, Min, Clamp ...........................................   Passed    0.01 sec
      Start  3: Degrees to Radians
 3/34 Test  #3: Degrees to Radians ........................................   Passed    0.00 sec
```

From here, you can inspect the outputs of the test snippets by going to `{buildVCPkg,buildO3}/test_snippets/`

## Running the OpenGL rasterizer (Silver level)

`glfwExample` loads the same JSON scenes as the ray tracer and draws them in real time with OpenGL. Shading (Lambertian and Blinn-Phong) is done on the GPU in `OpenGL/shaders/vertex_normals.glsl` and `fragment_normals.glsl`.

The shaders are found relative to your CWD, so **run it from the project root**. The default scene lives in the `sceneData` submodule, so fetch that once first.

```bash
git submodule update --init   # once, for sceneData/
make o3

# Fly around a scene (defaults to sceneData/scenes_A/spheresAndTriangles.json)
./buildO3/OpenGL/glfwExample sceneData/scenes_A/PhongExp.json

# Render one frame from the scene's camera to a PNG and exit
./buildO3/OpenGL/glfwExample sceneData/scenes_A/PhongExp.json opengl_PhongExp.png
```

`./runopengl.bash` builds and runs the default scene.

Supported shapes: `triangle`, `sphere`, `box`, `plane` and `mesh` (OBJ files, loaded with `ModelOBJ`). Spheres are tessellated into a unit UV sphere that each sphere places with its Model matrix. Big scenes are fine: `sceneData/scenes_A/lotsOTriangles.json` (69,666 triangles) and `sceneData/scenes_B/StanfordBunny.json` both run in real time.

### Controls

The camera starts exactly where the scene file puts it. Movement speed scales with the size of the scene.

| Input | Action |
|---|---|
| Left mouse drag | Look around (yaw / pitch) |
| Arrow keys | Look around |
| W / S | Fly forward / back |
| A / D | Strafe left / right |
| E / Q | Move up / down |
| Shift (held) | Move 4x faster |
| R | Reset to the scene's camera |
| L | Start/stop the light circling the scene |
| F | Cycle shading: each material's own model, then Lambertian, Blinn-Phong and normals for everything |
| P | Save a screenshot to `opengl_<scene>_<n>.png` in the current folder |
| T (held) | Print FPS |
| Esc | Quit |

### Side-by-side: ray tracer vs. rasterizer

`sceneData/scenes_A/PhongExp.json` (nine Blinn-Phong spheres, one point light):

| Ray tracer (`ts_gold`, linear rays) | OpenGL rasterizer (`glfwExample`) |
|---|---|
| ![Ray tracer](docs/silver/PhongExp_raytracer.png) | ![OpenGL](docs/silver/PhongExp_opengl.png) |

```bash
# Ray tracer (writes linear_PhongExp_rt.png, plus the parabolic_ and sine_ versions)
cd sceneData/scenes_A && ../../buildO3/test_snippets/ts_gold -i PhongExp.json -o PhongExp_rt.png -w 500 -a 1 -s 2 -d 5
# Rasterizer, from the project root
./buildO3/OpenGL/glfwExample sceneData/scenes_A/PhongExp.json PhongExp_gl.png
```

Both renderers read the camera, light and materials from the same file through `SceneLoader`, use the same vertical FOV (`SceneLoader::verticalFovDeg`), the same Lambertian and Blinn-Phong formulas (no ambient term, no light falloff), the same sky gradient background and the same gamma (2.2). That's why the two images line up almost exactly. The differences that remain:

- **No shadows in the rasterizer.** The ray tracer fires a shadow ray to the light for every hit. The rasterizer only looks at the surface normal, so surfaces facing the light are lit even if something is in the way. Shading on the dark side of each sphere matches because that comes from the normal, not from shadow rays.
- **No reflections.** `Metal`/`Mirror` materials bounce rays in the ray tracer. The rasterizer draws them as Lambertian using their diffuse colour.
- **Spheres are polygons.** Each sphere is 32 x 64 quads. Normals are interpolated across each triangle, so shading is smooth, but the silhouette is very slightly faceted when you fly close.
- **Highlights are evaluated per pixel in both**, so Blinn-Phong highlights match in size and position. On very low-poly meshes they would drift a little, because interpolated normals are not exactly the true surface normal.
- **Anti-aliasing differs.** The ray tracer jitters `s x s` rays per pixel. The rasterizer uses 4x MSAA, which only smooths geometry edges.
- **One light.** The shaders handle a single point light (the first in the file). Scenes with more lights look darker than in the ray tracer.
- **Shapes the ray tracer can't load.** `box` and `mesh` shapes throw in the ray tracer's `SceneLoader::finalize()`, but the rasterizer draws them.

### Creative scene: the dragon's hoard

`scenes/dragonHoard.json`: the Stanford dragon (100k triangles) curled up on a pile of 140 gold coins and gems (Blinn-Phong spheres), in a stone room built from boxes. About 656k triangles in total. Press **L** and the light circles the room like a torch being carried around, so the highlights sweep across the gold and the dragon goes from fully lit to silhouetted against the back wall. Fly around with the usual controls.

```bash
./buildO3/OpenGL/glfwExample scenes/dragonHoard.json
```

| Scene camera | Light behind the dragon (L) |
|---|---|
| ![Dragon's hoard](docs/silver/dragonHoard.png) | ![Backlit](docs/silver/dragonHoard_backlit.png) |

## Running ts_gold

`ts_gold` is the gold-skill level executable, and requires a .json scene defined at runtime to function. Furthermore, it also needs a defined method to determine the image height. These options can be discovered in detail by running `ts_gold --help`:

```bash
make o3
cd buildO3/test_snippets/
./ts_gold --help
```

Output:

```text
Usage: ts_gold [OPTION...]
            -i <PATH/TO/INPUT> -o <PATH/TO/OUTPUT> <-a {aspect ratio} | -h
            {image height} | -H {sensor height / image-plane width} -f {focal
            length}>
Generate a scene using 3 different ray types (linear, parabolic, sine)

  -a, --aspect=aspect_ratio  Aspect ratio, w:h. Overwrites height if set,
                             calculated if unset
  -d, --depth=recursion_depth   Number of times a ray should recursively bounce
                             into the scene
  -f, --focal=focal_len      Focal length. Must also set sensor height.
                             Overwrites fov if set
  -g, --gamma=gamma_correction   Set gamma correction. Set to -1 to turn off,
                             set to a positive number for the amount to correct
                             by
  -h, --iheight=image_height Image height. Overridden if aspect is set
  -H, --sensor=sensor_height Sensor height. Must also set focal length.
                             Overwrites fov if set
  -i, --scene=input          Scene to be rendered. Currently must be .json
                             scene file
  -o, --output=output        Path to output the image to
  -s, --sgperpixel=samples   Square root number of samples to take per pixel
                             (actual rpp is this ^2)
  -v, --vfov=vertical_fov    Vertical fov. Overwrites focal length and sensor
                             height if set, calculated if unset
  -w, --iwidth=image_width   Image width
  -?, --help                 Give this help list
      --usage                Give a short usage message
  -V, --version              Print program version

Mandatory or optional arguments to long options are also mandatory or optional
for any corresponding short options.

Report bugs to <walst110@umn.edu>.
```

To build the final/gold scene render, run these commands:

```bash
make o3
cd ./buildO3/test_snippets/
./ts_gold -i ../../gold-scene.json -o gold_out.png -w 2500 -a 1 -v 20 -d 25 -s 6
```

Or just execute the render script

```bash
./gold-render.bash
```
