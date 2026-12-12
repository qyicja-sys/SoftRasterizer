#pragma once
#include <string>
#include "tgaimage.h"

class Buffer;
class Model;
class camera;

// 阶段 1、2 的绘制逻辑：只做几何填充，不涉及相机/投影/光照。
namespace demo {

// 阶段 3 的四个管线截断位置
enum class PipelineStage {
    ModelView,    // 只有 modelView，正交映射
    Perspective,  // modelView + perspective
    Clipper,      // modelView + perspective + clipper
    Viewport      // modelView + perspective + clipper + viewport
};

// 阶段 1：用 Bresenham 画线算法在画布上画两条线
void renderStage1(TGAImage& framebuffer);

// 阶段 2：直接把模型空间的 x/y 映射到屏幕，用面颜色 + 深度缓冲绘制模型图。
// 不经过 modelView / perspective / clipper / viewport。
// 返回 false 表示模型加载失败。
bool renderStage2(TGAImage& framebuffer, const std::string& modelPath);

// 阶段 8：用 Bresenham 画线算法绘制模型线框图。
// 返回 false 表示模型加载失败。
bool renderWireframe(TGAImage& framebuffer, const std::string& modelPath);

// 阶段 3：渲染单个子阶段的一帧。
// zBuffer 由调用方复用，函数内部每帧清空；framebuffer 需要调用方先填好背景。
void renderStage3Frame(TGAImage& framebuffer, const Model& model, camera& cam,
                       PipelineStage stage, Buffer& zBuffer);

}  // namespace demo
