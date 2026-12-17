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

## Running the OpenGL example

The OpenGL example is written such that your CWD is used to find the shaders. Your CWD must be the project source for it to work

```bash
# Build the project
make all

# Run the example
./build{VCPkg,O3}/OpenGL/glfwExample
```

Or, just use the included script

```bash
./runopengl.bash
```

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
