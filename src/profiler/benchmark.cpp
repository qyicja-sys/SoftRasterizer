#include "Profiler.h"
#include "render/render.h"
#include "scene/scene.h"
#include "camera/camera.h"
#include "tgaimage.h"
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <iomanip>
#ifdef _OPENMP
#error Benchmark requires a single-threaded build without OpenMP
#endif

static void measure(const Scene& scene, std::ostream& csv, int size, char level, int count) {
    perf::level = level;
    camera cam(1000.f * size / 1024, size, size);
    cam.setPosition(Vec3(-1, 0, 2));
    cam.setCenter(Vec3(0, 0, 0));
    cam.setUp(Vec3(0, 1, 0));
    cam.setFov();
    cam.setRotation(Vec3(0, 0, 0));
    TGAImage image(size, size, TGAImage::RGB);
    Render renderer(size, size);
    for (int i = -3; i < count; ++i) {
        std::srand(1);
        image.clear({177, 195, 209, 255});
        perf::stats = {};
        renderer.render(scene, cam, image);
        if (i < 0) continue;
        const auto& s = perf::stats;
        const double other = s.frame - s.shadow - s.geometry - s.ao - s.blur - s.color;
        if (!s.valid || other < 0 || s.valid > s.covered - s.rejected)
            throw std::runtime_error("Invalid frame");
        csv << size << ',' << level << ',' << i+1 << ',' << s.frame << ',' << s.shadow
            << ',' << s.geometry << ',' << s.ao << ',' << s.blur << ',' << s.color
            << ',' << other << ',' << s.input << ',' << s.clipped << ',' << s.culled
            << ',' << s.rasterized << ',' << s.tested << ',' << s.offscreen
            << ',' << s.covered << ',' << s.rejected << ',' << s.shaded << ','
            << s.valid << ',' << s.samples << std::endl;
    }
    const auto id = std::to_string(size) + level;
    if (!image.write_tga_file("out/perf/" + id + ".tga", false))
        throw std::runtime_error("Cannot write " + id);
    std::cout << id << " " << perf::stats.frame << " ms" << std::endl;
}

int main(int argc, char** argv) {
    const int count = argc == 2 ? std::stoi(argv[1]) : 30;
    if (count < 1 || argc > 2) return 1;
    Scene scene;
    scene.loadModel("obj/diablo3_pose/diablo3_pose.obj");
    scene.loadModel("obj/floor.obj");
    if (scene.getModels().size() != 2) return 1;
    for (const auto& m : scene.getModels()) if (!m.nfaces_V()) return 1;
    std::ofstream csv("out/perf/frames.csv");
    csv.exceptions(std::ios::failbit | std::ios::badbit);
    csv << std::fixed << std::setprecision(6)
        << "size,level,run,frame,shadow,geometry,ao,blur,color,other,input,clipped,culled,"
           "rasterized,tested,offscreen,covered,rejected,shaded,valid,samples\n";
    for (char level = 'A'; level <= 'G'; ++level) measure(scene, csv, 800, level, count);
    for (int size : {400, 1200, 1600, 2000}) measure(scene, csv, size, 'G', count);
}
