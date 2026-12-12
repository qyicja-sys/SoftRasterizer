#include "tgaimage.h"
#include "camera/camera.h"
#include "demo/demoRunner.h"
#include "render/render.h"
#include "scene/scene.h"

#include <direct.h>

#include <fstream>
#include <iostream>
#include <string>

namespace {
// 双击运行时工作目录是 exe 所在的 build/bin，而模型和输出路径都相对项目根目录。
// 找不到模型时切到 build/bin 的上两级（项目根）。
void ensureProjectDirectory(const char* executablePath) {
    std::ifstream probe("obj/diablo3_pose/diablo3_pose.obj");
    if (probe.good()) {
        return;
    }
    std::string directory = executablePath != nullptr ? executablePath : "";
    const std::size_t slash = directory.find_last_of("/\\");
    directory = slash == std::string::npos ? "." : directory.substr(0, slash);
    _chdir((directory + "/../..").c_str());
}
}  // namespace

// TGAColor 的通道类型是 std::uint8_t，取值范围 0~255。
// 写成 256 属于常量表达式中的窄化转换（ill-formed），会直接编译失败。
// 注意通道顺序是 BGRA：与 tinyrenderer 一致的 RGB(209, 195, 177) 背景。
constexpr TGAColor background = {177, 195, 209, 255};

// 画布（帧缓冲）尺寸：1024×1024 像素
constexpr int width  = 1024;
constexpr int height = 1024;

int main(int argc, char** argv) {
    // 带参数时进入多阶段演示；不带参数保持原有的单帧场景渲染
    // 两种模式都先修正工作目录：从 build/bin 启动时切到项目根
    ensureProjectDirectory(argv[0]);

    if (argc > 1) {
        return demo::runCommandLine(argc, argv);
    }

    // 1. 创建帧缓冲，并用浅米灰填满背景
    TGAImage framebuffer(width, height, TGAImage::RGB);
    framebuffer.clear(background);

    // 2. 设置相机：与 tinyrenderer 一致，从左前方看向原点
    // 相机必须在模型前方：worldToCamera 里 z 取反后，要求 position.z > 模型最大 z。
    // 放在原点等于站在模型内部，顶点会被判为无效，最终渲染出一片黑。
    camera newCamera(1000, width, height);
    newCamera.setPosition(Vec3(-1, 0, 2));
    newCamera.setCenter(Vec3(0, 0, 0));
    newCamera.setUp(Vec3(0, 1, 0));
    newCamera.setFov();
    newCamera.setRotation(Vec3(0, 0, 0));

    // 3. 加载模型：可多次调用 loadModel 加载多个模型
    // 路径相对于当前工作目录，VSCode 的 launch.json 已把 cwd 设为项目根目录
    Scene scene;
    // diablo 模型脚底正好在 y=-1，与地面同高，无需额外平移
    scene.loadModel("obj/diablo3_pose/diablo3_pose.obj", Vec3(0, 0, 0), Vec3(0, 0, 0), Vec3(1, 1, 1));
    scene.loadModel("obj/floor.obj", Vec3(0, 0, 0), Vec3(0, 0, 0), Vec3(1, 1, 1));

    // 4. 渲染整个场景
    Render renderer(width, height);
    renderer.render(scene, newCamera, framebuffer);

    // 5. 输出 TGA
    // vflip 必须显式传 false：write_tga_file 默认 vflip=true，
    // 会把文件头声明成“左下角为原点”，导致看图软件再上下翻转一次。
    _mkdir("out");
    framebuffer.write_tga_file("out/scene.tga", false);

    std::cout << "已输出 out/scene.tga" << std::endl;

    // 无参数启动通常是双击 exe：控制台会随进程结束立刻关闭，
    // 暂停一下方便查看结果（从终端运行也就多按一次回车）
    std::cout << "按回车键退出..." << std::endl;
    std::cin.get();

    return 0;
}