#define _GNU_SOURCE 1

#include "cwrender/CWRender.hpp"
#include "SceneLoader.hpp"
#include "SceneParser_JSON.hpp"

#include <cstddef>
#include <argp.h>
#include <cstdio>
#include <string>

using namespace cwrender;

#define ERRNEXIT(status, fmt, ...) \
    do { \
        std::fprintf(stderr, fmt __VA_OPT__(,) __VA_ARGS__); \
        std::exit((status)); \
    } while(0)

#pragma region argp setup
const char* argp_program_version = "1.0.0";
const char* argp_program_bug_address = "<walst110@umn.edu>";

struct passed {
    double aspect, vfov, focal_depth, sensor_height, gamma;
    int iwidth, iheight, samplegrid, recursion_depth;
    char* scene_path; char* output_path;
};

static error_t parser_fn(int key, char *arg, struct argp_state *state) {
    struct passed* args = static_cast<struct passed*>(state->input);
    switch (key) {
        case 'w': args->iwidth =            std::stoi(arg); break;
        case 'h': args->iheight =           std::stoi(arg); break;
        case 'a': args->aspect =            std::stod(arg); break;
        case 'v': args->vfov =              std::stod(arg); break;
        case 'f': args->focal_depth =       std::stod(arg); break;
        case 'H': args->sensor_height =     std::stod(arg); break;
        case 's': args->samplegrid =        std::stoi(arg); break;
        case 'i': args->scene_path =        arg;                break;
        case 'o': args->output_path =       arg;                break;
        case 'd': args->recursion_depth =   std::stoi(arg); break;
        case 'g': args->gamma =             std::stod(arg); break;

        case ARGP_KEY_ARG: argp_error(state, "non-option arguments are not allowed"); break;
        case ARGP_KEY_END:
        if(state->arg_num) argp_error(state, "non-option arguments are not allowed");
        if(!args->scene_path) argp_error(state, "input scene not specified");
        if(!args->output_path) argp_error(state, "output path not specified");
        break;

        default: return ARGP_ERR_UNKNOWN;
    }

    return 0;
}

const struct argp_option options[]{
    // {.name = "", .key = '', .arg = "", .flags = 0, .doc = ""},
    {.name = "iwidth",      .key = 'w', .arg = "image_width",       .flags = 0, .doc = "Image width"},
    {.name = "iheight",     .key = 'h', .arg = "image_height",      .flags = 0, .doc = "Image height. Overridden if aspect is set"},
    {.name = "aspect",      .key = 'a', .arg = "aspect_ratio",      .flags = 0, .doc = "Aspect ratio, w:h. Overwrites height if set, calculated if unset"},
    {.name = "vfov",        .key = 'v', .arg = "vertical_fov",      .flags = 0, .doc = "Vertical fov. Overwrites focal length and sensor height if set, calculated if unset"},
    {.name = "focal",       .key = 'f', .arg = "focal_len",         .flags = 0, .doc = "Focal length. Must also set sensor height. Overwrites fov if set"},
    {.name = "sensor",      .key = 'H', .arg = "sensor_height",     .flags = 0, .doc = "Sensor height. Must also set focal length. Overwrites fov if set"},
    {.name = "sgperpixel",  .key = 's', .arg = "samples",           .flags = 0, .doc = "Square root number of samples to take per pixel (actual rpp is this ^2)"},
    {.name = "scene",       .key = 'i', .arg = "input",             .flags = 0, .doc = "Scene to be rendered. Currently must be .json scene file"},
    {.name = "output",      .key = 'o', .arg = "output",            .flags = 0, .doc = "Path to output the image to"},
    {.name = "depth",       .key = 'd', .arg = "recursion_depth",   .flags = 0, .doc = "Number of times a ray should recursively bounce into the scene"},
    {.name = "gamma",       .key = 'g', .arg = "gamma_correction", .flags = 0, .doc = "Set gamma correction. Set to -1 to turn off, set to a positive number for the amount to correct by"},
    {0}
};

const static struct argp parser_st {
    .options = options,
    .parser = parser_fn,
    .args_doc = "SAMPLE TEXT .args_doc",
    .doc = "SAMPLE TEXT .doc"
};

#define PARSEARGS(input) \
    do { \
        error_t apres = argp_parse(&parser_st, argc, argv, 0, NULL, (void*)(&(input))); \
        if(apres) ERRNEXIT(1, "<ts_gold::PARSEARGS> ERROR: Encountered error while parsing inputs\n",); \
    } while(0)

#pragma endregion

int main(int argc, char *argv[]) {
    struct passed args{
        .iwidth = 2500,
        .samplegrid = 8,
        .recursion_depth = 5
    };
    PARSEARGS(args);

    Scene<double, 3> world;
    auto loader = std::make_shared<SceneLoader>(world);
    SceneParser_JSON(loader).parseFileData(args.scene_path);
    loader->finalize();

    auto camera = loader->makeCamera(args.aspect, args.iwidth);   // aspect, image width
    camera.samplegrid = args.samplegrid;

    auto fb = Framebuffer<double, 3>{(std::size_t)camera.get_iwidth(), (std::size_t)camera.get_iheight()};
    fb.clear();

    // TODO: Render the image several times using different rays each time
    // Start loop
    camera.rendertobuffer(fb, [&world, &camera, &args](const RayX<double, 3>& r) {
        return camera.raycolor(world, r, Interval<double>::camera(), args.recursion_depth);
    });

    PNGRenderer<double>(fb, args.output_path).render((args.gamma >= 0), args.gamma);
    // End loop

    return 0;
}