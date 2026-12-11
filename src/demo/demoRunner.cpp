#include "demo/demoRunner.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <string>
#include <vector>

#include "buffer/buffer.h"
#include "camera/camera.h"
#include "demo/stageRenderer.h"
#include "model/model.h"
#include "render/render.h"
#include "render/renderOptions.h"
#include "scene/scene.h"
#include "tgaimage.h"
#include "video/videoWriter.h"

namespace demo {
namespace {

// 输出规格：图片与视频统一 1440×1080
constexpr int kWidth = 1440;
constexpr int kHeight = 1080;
constexpr int kFps = 60;
constexpr int kDurationSeconds = 20;
constexpr int kTotalFrames = kFps * kDurationSeconds;  // 1200 帧

constexpr TGAColor kLightBackground{177, 195, 209, 255};  // BGRA，与现有场景背景一致
constexpr TGAColor kDarkBackground{32, 32, 40, 255};      // 深色背景，突出面颜色

const char* const kModelPath = "obj/diablo3_pose/diablo3_pose.obj";
const char* const kFloorPath = "obj/floor.obj";
const char* const kOutputDir = "out/stages";
const char* const kSegmentDir = "out/stages/segments";
const char* const kFfmpegPath = "tools/ffmpeg/bin/ffmpeg.exe";

// 相机环绕参数：半径按模型大小选取，高度略高于模型中心
constexpr double kOrbitRadius = 2.4;
constexpr double kOrbitHeight = 0.4;
// 20 秒内绕模型转两圈，转速比单圈快一倍
constexpr int kOrbitTurns = 2;

struct DemoOptions {
    int frames = kTotalFrames;   // 本次渲染帧数，默认完整 1200 帧
    int segmentFrames = 300;     // 分段大小；帧数超过该值时才分段
};

struct Stage3Video {
    PipelineStage stage;
    const char* name;
};

const Stage3Video kStage3Videos[] = {
    {PipelineStage::ModelView, "03_1_modelview"},
    {PipelineStage::Perspective, "03_2_perspective"},
    {PipelineStage::Clipper, "03_3_clipper"},
    {PipelineStage::Viewport, "03_4_viewport"},
};

// 把 TGA 转成 PNG，方便直接查看。项目已自带 ffmpeg，缺失时只保留 TGA。
void convertToPng(const std::string& tgaPath, const std::string& pngPath) {
    const std::filesystem::path ffmpegPath =
        std::filesystem::absolute(kFfmpegPath);
    std::error_code ec;
    if (!std::filesystem::exists(ffmpegPath, ec)) {
        return;
    }
    // std::system 实际执行 cmd /c；命令首尾各补一个引号，
    // 防止 cmd 剥离 ffmpeg 路径两端的引号后把 "tools" 当成命令。
    const std::string command = "\"\"" + ffmpegPath.string() +
                                "\" -y -loglevel error -i \"" + tgaPath +
                                "\" \"" + pngPath + "\"\"";
    if (std::system(command.c_str()) != 0) {
        std::cerr << "[Demo] PNG 转换失败：" << pngPath << std::endl;
    }
}

bool saveImage(const TGAImage& image, const std::string& name) {
    const std::string tgaPath = std::string(kOutputDir) + "/" + name + ".tga";
    // vflip 必须为 false：TGAImage 的第 0 行就是画面顶部
    if (!image.write_tga_file(tgaPath, false)) {
        std::cerr << "[Demo] 图片写入失败：" << tgaPath << std::endl;
        return false;
    }
    convertToPng(tgaPath, std::string(kOutputDir) + "/" + name + ".png");
    std::cout << "[Demo] 已输出 " << tgaPath << std::endl;
    return true;
}

bool runStage1() {
    TGAImage framebuffer(kWidth, kHeight, TGAImage::RGB);
    framebuffer.clear(kLightBackground);
    renderStage1(framebuffer);
    return saveImage(framebuffer, "01_lines");
}

bool runStage2() {
    TGAImage framebuffer(kWidth, kHeight, TGAImage::RGB);
    framebuffer.clear(kDarkBackground);
    if (!renderStage2(framebuffer, kModelPath)) {
        return false;
    }
    return saveImage(framebuffer, "02_model_raw");
}

// 用 ffmpeg concat 把多个分段拼成完整视频
bool concatSegments(const std::vector<std::string>& segments, const std::string& outputPath) {
    if (segments.empty()) {
        return false;
    }
    // 只有一段时直接作为最终文件，避免多一次拷贝
    if (segments.size() == 1) {
        std::error_code ec;
        std::filesystem::copy_file(segments.front(), outputPath,
                                   std::filesystem::copy_options::overwrite_existing, ec);
        if (ec) {
            std::cerr << "[Demo] 复制视频失败：" << ec.message() << std::endl;
            return false;
        }
        return true;
    }

    const std::string listPath = std::string(kSegmentDir) + "/concat_list.txt";
    std::ofstream list(listPath);
    if (!list.is_open()) {
        std::cerr << "[Demo] 无法创建 concat 列表：" << listPath << std::endl;
        return false;
    }
    for (const std::string& segment : segments) {
        // concat 列表使用正斜杠绝对路径，避免反斜杠被当作转义字符
        list << "file '" << std::filesystem::absolute(segment).generic_string() << "'\n";
    }
    list.close();

    const std::string command = "\"\"" + std::filesystem::absolute(kFfmpegPath).string() +
                                "\" -y -loglevel error -f concat -safe 0 -i \"" + listPath +
                                "\" -c copy \"" + outputPath + "\"\"";
    if (std::system(command.c_str()) != 0) {
        std::cerr << "[Demo] 视频拼接失败：" << outputPath << std::endl;
        return false;
    }
    return true;
}

// 通用视频渲染：负责分段、编码与拼接；每帧调用 renderFrame(framebuffer, frame)
bool renderVideo(const std::string& name, const DemoOptions& options,
                 const std::function<void(TGAImage&, int)>& renderFrame) {
    const int frames = std::clamp(options.frames, 1, kTotalFrames);
    const int segmentFrames = std::clamp(options.segmentFrames, 1, kTotalFrames);
    const bool preview = frames < kTotalFrames;
    const bool segmented = frames > segmentFrames;

    TGAImage framebuffer(kWidth, kHeight, TGAImage::RGB);
    std::vector<std::string> segments;

    std::cout << "[Demo] 开始渲染 " << name << "，" << frames
              << " 帧，分段大小 " << (segmented ? segmentFrames : frames) << std::endl;

    for (int segStart = 0; segStart < frames; segStart += segmentFrames) {
        const int segEnd = std::min(segStart + segmentFrames, frames);
        const std::string segmentPath = std::string(kSegmentDir) + "/" + name + "_" +
                                        std::to_string(segStart) + "-" +
                                        std::to_string(segEnd - 1) + ".mp4";

        VideoWriter::Config config;
        config.width = kWidth;
        config.height = kHeight;
        config.fps = kFps;
        config.durationSeconds = static_cast<double>(segEnd - segStart) / kFps;
        config.outputPath = segmented ? segmentPath
                                      : (std::string(kOutputDir) + "/" + name +
                                         (preview ? "_preview.mp4" : ".mp4"));
        config.ffmpegPath = kFfmpegPath;
        config.preset = "veryfast";
        config.crf = 20;

        VideoWriter writer(config);
        if (!writer.open()) {
            return false;
        }

        for (int frame = segStart; frame < segEnd; ++frame) {
            renderFrame(framebuffer, frame);
            if (!writer.writeFrame(framebuffer)) {
                writer.close();
                return false;
            }

            if ((frame + 1) % 60 == 0 || frame + 1 == segEnd) {
                std::cout << "[Demo] " << name << " " << (frame + 1)
                          << "/" << frames << " 帧" << std::endl;
            }
        }

        if (!writer.close()) {
            return false;
        }
        if (segmented) {
            segments.push_back(segmentPath);
        }
    }

    const std::string finalPath = std::string(kOutputDir) + "/" + name +
                                  (preview ? "_preview.mp4" : ".mp4");
    if (segmented && !concatSegments(segments, finalPath)) {
        return false;
    }
    std::cout << "[Demo] 已输出 " << finalPath << std::endl;
    return true;
}

// 相机水平环绕；用完整 1200 帧作为角度分母，预览与正式视频轨迹一致
void updateOrbitCamera(camera& cam, int frame) {
    const double angle = 2.0 * M_PI * kOrbitTurns * frame / kTotalFrames;
    cam.setPosition(Vec3(kOrbitRadius * std::sin(angle), kOrbitHeight,
                         kOrbitRadius * std::cos(angle)));
}

// 焦距按画面高度等比缩放，保证 1440×1080 与 1024 基准构图一致
camera makeCamera() {
    camera cam(1000.0f * kHeight / 1024.0f, kWidth, kHeight);
    cam.setCenter(Vec3(0, 0, 0));
    cam.setUp(Vec3(0, 1, 0));
    cam.setRotation(Vec3(0, 0, 0));
    cam.setFov();
    return cam;
}

bool runStage3(const Stage3Video& video, const DemoOptions& options) {
    Model model;
    if (!model.load(kModelPath)) {
        std::cerr << "[Demo] 模型加载失败：" << kModelPath << std::endl;
        return false;
    }
    // modelView 会乘模型矩阵；Model 默认构造的矩阵是全零，必须显式设为单位变换
    model.setModelMatrix(Vec3(0, 0, 0), Vec3(0, 0, 0), Vec3(1, 1, 1));

    camera cam = makeCamera();
    Buffer zBuffer(kWidth, kHeight);

    return renderVideo(video.name, options, [&](TGAImage& framebuffer, int frame) {
        updateOrbitCamera(cam, frame);
        framebuffer.clear(kDarkBackground);
        renderStage3Frame(framebuffer, model, cam, video.stage, zBuffer);
    });
}

bool runStage3All(const DemoOptions& options) {
    for (const Stage3Video& video : kStage3Videos) {
        if (!runStage3(video, options)) {
            return false;
        }
    }
    return true;
}

// 阶段 4：单模型，最基础的 Phong 光照；不采样贴图、法线贴图、阴影和 SSAO
bool runStage4(const DemoOptions& options) {
    Scene scene;
    scene.loadModel(kModelPath, Vec3(0, 0, 0), Vec3(0, 0, 0), Vec3(1, 1, 1));

    camera cam = makeCamera();
    Render renderer(kWidth, kHeight);

    RenderOptions renderOptions;
    renderOptions.useDiffuseMap = false;
    renderOptions.useNormalMap = false;
    renderOptions.useSpecular = true;
    renderOptions.useShadow = false;
    renderOptions.useSSAO = false;
    renderOptions.flatShading = false;
    renderOptions.baseColor = Vec3(0.8, 0.8, 0.8);

    return renderVideo("04_phong", options, [&](TGAImage& framebuffer, int frame) {
        updateOrbitCamera(cam, frame);
        framebuffer.clear(kDarkBackground);
        renderer.render(scene, cam, framebuffer, renderOptions);
    });
}

// 阶段 5：多模型（diablo + floor），按 1~4 递进 diffuse 材质、平滑着色、
// 切线空间法线贴图、阴影贴图
bool runStage5(int variant, const DemoOptions& options) {
    Scene scene;
    scene.loadModel(kModelPath, Vec3(0, 0, 0), Vec3(0, 0, 0), Vec3(1, 1, 1));
    scene.loadModel(kFloorPath, Vec3(0, 0, 0), Vec3(0, 0, 0), Vec3(1, 1, 1));

    camera cam = makeCamera();
    Render renderer(kWidth, kHeight);

    RenderOptions renderOptions;
    renderOptions.useDiffuseMap = true;
    renderOptions.useSpecular = false;   // 阶段 5 只演示材质，不计算高光
    renderOptions.useSSAO = false;
    renderOptions.useNormalMap = (variant >= 3);
    renderOptions.useShadow = (variant == 4);
    renderOptions.flatShading = (variant == 1);
    // 阶段 5 使用左前上方的侧光：面法线的块状、法线贴图细节和阴影都更明显
    renderOptions.lightPosition = Vec3(-2.5, 2.0, 2.0);

    const char* const names[] = {
        "05_1_diffuse",
        "05_2_diffuse_smooth",
        "05_3_diffuse_smooth_normal",
        "05_4_diffuse_smooth_normal_shadow",
    };

    return renderVideo(names[variant - 1], options, [&](TGAImage& framebuffer, int frame) {
        updateOrbitCamera(cam, frame);
        framebuffer.clear(kDarkBackground);
        renderer.render(scene, cam, framebuffer, renderOptions);
    });
}

bool runStage5All(const DemoOptions& options) {
    for (int variant = 1; variant <= 4; ++variant) {
        if (!runStage5(variant, options)) {
            return false;
        }
    }
    return true;
}

// 阶段 6：在 5-4 基础上加入屏幕空间环境光遮蔽（SSAO）
bool runStage6(const DemoOptions& options) {
    Scene scene;
    scene.loadModel(kModelPath, Vec3(0, 0, 0), Vec3(0, 0, 0), Vec3(1, 1, 1));
    scene.loadModel(kFloorPath, Vec3(0, 0, 0), Vec3(0, 0, 0), Vec3(1, 1, 1));

    camera cam = makeCamera();
    Render renderer(kWidth, kHeight);

    // 完整效果：diffuse + 平滑着色 + 切线空间法线贴图 + 阴影 + SSAO
    RenderOptions renderOptions;
    renderOptions.useDiffuseMap = true;
    renderOptions.useSpecular = false;
    renderOptions.useNormalMap = true;
    renderOptions.useShadow = true;
    renderOptions.useSSAO = true;
    renderOptions.flatShading = false;
    renderOptions.lightPosition = Vec3(-2.5, 2.0, 2.0);

    return renderVideo("06_ssao", options, [&](TGAImage& framebuffer, int frame) {
        updateOrbitCamera(cam, frame);
        framebuffer.clear(kDarkBackground);
        renderer.render(scene, cam, framebuffer, renderOptions);
    });
}

// 把 "1,2,3.1,5.3" 或 "all" 拆成阶段编号。
// 3 表示阶段 3 的全部子阶段，31~34 表示 3.1~3.4；
// 5 表示阶段 5 的全部子阶段，51~54 表示 5.1~5.4。
std::vector<int> parseStages(const std::string& value) {
    std::vector<int> stages;
    if (value == "all") {
        stages = {1, 2, 3, 4, 5, 6};
        return stages;
    }

    std::size_t start = 0;
    while (start <= value.size()) {
        const std::size_t comma = value.find(',', start);
        const std::string token = value.substr(start, comma == std::string::npos
                                                          ? std::string::npos
                                                          : comma - start);
        if (!token.empty()) {
            if (token == "3.1") {
                stages.push_back(31);
            } else if (token == "3.2") {
                stages.push_back(32);
            } else if (token == "3.3") {
                stages.push_back(33);
            } else if (token == "3.4") {
                stages.push_back(34);
            } else if (token == "5.1") {
                stages.push_back(51);
            } else if (token == "5.2") {
                stages.push_back(52);
            } else if (token == "5.3") {
                stages.push_back(53);
            } else if (token == "5.4") {
                stages.push_back(54);
            } else {
                stages.push_back(std::stoi(token));
            }
        }
        if (comma == std::string::npos) {
            break;
        }
        start = comma + 1;
    }
    return stages;
}

void printUsage() {
    std::cerr << "用法：SoftRasterizer --stage 1|2|3|4|5|6|3.1~3.4|5.1~5.4|all"
              << " [--frames N] [--segment N]" << std::endl;
}

}  // namespace

int runCommandLine(int argc, char** argv) {
    DemoOptions options;
    std::vector<int> stages;

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--stage" && i + 1 < argc) {
            stages = parseStages(argv[++i]);
        } else if (arg == "--frames" && i + 1 < argc) {
            options.frames = std::stoi(argv[++i]);
        } else if (arg == "--segment" && i + 1 < argc) {
            options.segmentFrames = std::stoi(argv[++i]);
        } else {
            printUsage();
            return 1;
        }
    }

    if (stages.empty()) {
        printUsage();
        return 1;
    }

    std::error_code ec;
    std::filesystem::create_directories(kOutputDir, ec);
    std::filesystem::create_directories(kSegmentDir, ec);
    if (ec) {
        std::cerr << "[Demo] 无法创建输出目录：" << kOutputDir << std::endl;
        return 1;
    }

    for (int stage : stages) {
        bool ok = false;
        switch (stage) {
            case 1:
                ok = runStage1();
                break;
            case 2:
                ok = runStage2();
                break;
            case 3:
                ok = runStage3All(options);
                break;
            case 4:
                ok = runStage4(options);
                break;
            case 5:
                ok = runStage5All(options);
                break;
            case 6:
                ok = runStage6(options);
                break;
            case 31:
                ok = runStage3(kStage3Videos[0], options);
                break;
            case 32:
                ok = runStage3(kStage3Videos[1], options);
                break;
            case 33:
                ok = runStage3(kStage3Videos[2], options);
                break;
            case 34:
                ok = runStage3(kStage3Videos[3], options);
                break;
            case 51:
                ok = runStage5(1, options);
                break;
            case 52:
                ok = runStage5(2, options);
                break;
            case 53:
                ok = runStage5(3, options);
                break;
            case 54:
                ok = runStage5(4, options);
                break;
            default:
                std::cerr << "[Demo] 阶段 " << stage << " 尚未实现" << std::endl;
                return 1;
        }
        if (!ok) {
            return 1;
        }
    }
    return 0;
}

}  // namespace demo
