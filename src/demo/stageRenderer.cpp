#include "demo/stageRenderer.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <limits>
#include <vector>

#include "buffer/buffer.h"
#include "camera/camera.h"
#include "model/model.h"
#include "pipeline/clipper.h"
#include "pipeline/modelView.h"
#include "pipeline/perspective.h"
#include "pipeline/viewPort.h"
#include "vertex/vertex.h"

namespace demo {
namespace {

// 有向面积：与 rasterize 中使用的定义保持一致
double signedTriangleArea(double x, double y,
                          double bx, double by,
                          double cx, double cy) {
    return 0.5 * ((by - y) * (bx + x) + (cy - by) * (cx + bx) + (y - cy) * (x + cx));
}

// 同一个三角形每帧颜色稳定，避免演示图出现随机噪点
TGAColor faceColor(int faceIndex) {
    const std::uint32_t hash = static_cast<std::uint32_t>(faceIndex) * 2654435761u;
    return TGAColor{
        static_cast<std::uint8_t>(64 + (hash & 0xBF)),
        static_cast<std::uint8_t>(64 + ((hash >> 8) & 0xBF)),
        static_cast<std::uint8_t>(64 + ((hash >> 16) & 0xBF)),
        255};
}

// Bresenham 画线：移植自 video 分支的 line()，只保留两阶段实现需要的逻辑。
// 该实现用整数误差累计代替浮点斜率，不依赖全局状态。
void drawLine(int ax, int ay, int bx, int by, TGAImage& framebuffer, const TGAColor& color) {
    const bool steep = std::abs(ax - bx) < std::abs(ay - by);
    if (steep) {
        std::swap(ax, ay);
        std::swap(bx, by);
    }
    if (ax > bx) {
        std::swap(ax, bx);
        std::swap(ay, by);
    }

    int y = ay;
    int error = 0;
    for (int x = ax; x <= bx; ++x) {
        if (steep) {
            framebuffer.set(y, x, color);
        } else {
            framebuffer.set(x, y, color);
        }
        error += 2 * std::abs(by - ay);
        y += (by > ay ? 1 : -1) * (error > bx - ax);
        error -= 2 * (bx - ax) * (error > bx - ax);
    }
}

// 重心坐标填充 + 深度测试：算法来自 video 分支的 triangle_5。
// 阶段 2 不做背面剔除，正面/背面都写入，最终由深度缓冲保留更近的片元，
// 这样不依赖模型绕序，避免绕向判断错误导致整张图空白。
void fillTriangle(double ax, double ay, double az,
                  double bx, double by, double bz,
                  double cx, double cy, double cz,
                  TGAImage& framebuffer, Buffer& zBuffer, const TGAColor& color) {
    double area = signedTriangleArea(ax, ay, bx, by, cx, cy);
    if (std::abs(area) < 1e-12) {
        return;
    }
    // 统一为同一绕向，保证重心坐标可以统一用“非负”判断
    if (area < 0.0) {
        std::swap(bx, cx);
        std::swap(by, cy);
        std::swap(bz, cz);
        area = -area;
    }

    const int width = framebuffer.width();
    const int height = framebuffer.height();
    const int minX = std::clamp(static_cast<int>(std::floor(std::min({ax, bx, cx}))), 0, width - 1);
    const int maxX = std::clamp(static_cast<int>(std::ceil(std::max({ax, bx, cx}))), 0, width - 1);
    const int minY = std::clamp(static_cast<int>(std::floor(std::min({ay, by, cy}))), 0, height - 1);
    const int maxY = std::clamp(static_cast<int>(std::ceil(std::max({ay, by, cy}))), 0, height - 1);

    for (int y = minY; y <= maxY; ++y) {
        for (int x = minX; x <= maxX; ++x) {
            const double alpha = signedTriangleArea(x, y, bx, by, cx, cy) / area;
            const double beta  = signedTriangleArea(x, y, cx, cy, ax, ay) / area;
            const double gamma = signedTriangleArea(x, y, ax, ay, bx, by) / area;
            if (alpha < 0.0 || beta < 0.0 || gamma < 0.0) {
                continue;
            }

            const double depth = alpha * az + beta * bz + gamma * cz;
            const unsigned char z = static_cast<unsigned char>(std::clamp(depth, 0.0, 254.0));
            if (!zBuffer.testAndSet(x, y, z)) {
                continue;
            }
            framebuffer.set(x, y, color);
        }
    }
}

}  // namespace

void renderStage1(TGAImage& framebuffer) {
    const int width = framebuffer.width();
    const int height = framebuffer.height();

    // BGRA 顺序：红色 (0,0,255)，蓝色 (255,0,0)
    const TGAColor red{0, 0, 255, 255};
    const TGAColor blue{255, 0, 0, 255};

    // 两条斜率相反的线，各画 5 条相邻线形成可见的线宽
    for (int offset = -2; offset <= 2; ++offset) {
        drawLine(width / 12, height / 6 + offset,
                 width * 11 / 12, height * 5 / 6 + offset,
                 framebuffer, red);
        drawLine(width / 12, height * 5 / 6 + offset,
                 width * 11 / 12, height / 6 + offset,
                 framebuffer, blue);
    }
}

// 模型空间的屏幕映射：直接映射（不经过相机），自动居中并完整入画
struct ScreenMapping {
    double scale = 0;
    double centerX = 0;
    double centerY = 0;
    double minZ = 0;
    double maxZ = 0;

    void project(const Vec3& v, int width, int height, double& x, double& y, double& z) const {
        // 模型空间 x 向右、y 向上；屏幕 y 向下，因此 y 取反。
        x = width * 0.5 + (v.x - centerX) * scale;
        y = height * 0.5 - (v.y - centerY) * scale;
        // 相机位于 +z 方向：z 越大越近，深度值越小。
        z = (maxZ - v.z) / (maxZ - minZ) * 254.0;
    }
};

bool computeScreenMapping(const Model& model, int width, int height, ScreenMapping& mapping) {
    // 统计模型包围盒：直接把模型空间坐标映射到屏幕时需要先知道实际范围
    double minX = std::numeric_limits<double>::max();
    double maxX = std::numeric_limits<double>::lowest();
    double minY = std::numeric_limits<double>::max();
    double maxY = std::numeric_limits<double>::lowest();
    mapping.minZ = std::numeric_limits<double>::max();
    mapping.maxZ = std::numeric_limits<double>::lowest();
    for (int i = 0; i < model.nverts_V(); ++i) {
        const Vec3& v = model.vertV(i);
        minX = std::min(minX, v.x);
        maxX = std::max(maxX, v.x);
        minY = std::min(minY, v.y);
        maxY = std::max(maxY, v.y);
        mapping.minZ = std::min(mapping.minZ, v.z);
        mapping.maxZ = std::max(mapping.maxZ, v.z);
    }
    if (maxX <= minX || maxY <= minY || mapping.maxZ <= mapping.minZ) {
        return false;
    }

    // 留 10% 边距，按较小的缩放比例保证模型完整入画
    mapping.scale = 0.8 * std::min((width - 1) / (maxX - minX),
                                   (height - 1) / (maxY - minY));
    mapping.centerX = (minX + maxX) * 0.5;
    mapping.centerY = (minY + maxY) * 0.5;
    return true;
}

bool renderStage2(TGAImage& framebuffer, const std::string& modelPath) {
    Model model;
    if (!model.load(modelPath)) {
        return false;
    }
    if (model.nverts_V() == 0 || model.nfaces_V() == 0) {
        std::cerr << "[Stage2] 模型没有顶点或三角形：" << modelPath << std::endl;
        return false;
    }

    const int width = framebuffer.width();
    const int height = framebuffer.height();
    ScreenMapping mapping;
    if (!computeScreenMapping(model, width, height, mapping)) {
        std::cerr << "[Stage2] 模型包围盒退化，无法绘制" << std::endl;
        return false;
    }

    Buffer zBuffer(width, height);
    for (int i = 0; i < model.nfaces_V(); ++i) {
        const std::array<int, 3>& face = model.faceVert(i);
        double sx[3] = {};
        double sy[3] = {};
        double sz[3] = {};
        for (int j = 0; j < 3; ++j) {
            mapping.project(model.vertV(face.at(j)), width, height, sx[j], sy[j], sz[j]);
        }
        fillTriangle(sx[0], sy[0], sz[0],
                     sx[1], sy[1], sz[1],
                     sx[2], sy[2], sz[2],
                     framebuffer, zBuffer, faceColor(i));
    }
    return true;
}

// 阶段 8：用 Bresenham 画线算法绘制模型线框（不填充三角面）
bool renderWireframe(TGAImage& framebuffer, const std::string& modelPath) {
    Model model;
    if (!model.load(modelPath)) {
        return false;
    }
    if (model.nverts_V() == 0 || model.nfaces_V() == 0) {
        std::cerr << "[Wireframe] 模型没有顶点或三角形：" << modelPath << std::endl;
        return false;
    }

    const int width = framebuffer.width();
    const int height = framebuffer.height();
    ScreenMapping mapping;
    if (!computeScreenMapping(model, width, height, mapping)) {
        std::cerr << "[Wireframe] 模型包围盒退化，无法绘制" << std::endl;
        return false;
    }

    const TGAColor edgeColor{220, 220, 220, 255};
    for (int i = 0; i < model.nfaces_V(); ++i) {
        const std::array<int, 3>& face = model.faceVert(i);
        int sx[3] = {};
        int sy[3] = {};
        for (int j = 0; j < 3; ++j) {
            double x = 0;
            double y = 0;
            double z = 0;
            mapping.project(model.vertV(face.at(j)), width, height, x, y, z);
            sx[j] = static_cast<int>(std::lround(x));
            sy[j] = static_cast<int>(std::lround(y));
        }
        for (int j = 0; j < 3; ++j) {
            const int k = (j + 1) % 3;
            drawLine(sx[j], sy[j], sx[k], sy[k], framebuffer, edgeColor);
        }
    }
    return true;
}

void renderStage3Frame(TGAImage& framebuffer, const Model& model, camera& cam,
                       PipelineStage stage, Buffer& zBuffer) {
    const int width = framebuffer.width();
    const int height = framebuffer.height();
    zBuffer.clear();

    // 模型矩阵由调用方设为单位矩阵，这里只做视图变换
    modelView view;
    view.lookat(cam, model);
    const mat<4, 4, double> modelViewMatrix = view.getModelViewMatrix();

    // 相机环绕时最近/最远点会变化，每帧重新统计相机空间 z 范围
    double nearZ = std::numeric_limits<double>::max();
    double farZ = std::numeric_limits<double>::lowest();
    for (int i = 0; i < model.nverts_V(); ++i) {
        const Vec4 camPos = modelViewMatrix * model.vertV(i).toVec4();
        if (camPos.z > 0.0) {
            nearZ = std::min(nearZ, camPos.z);
            farZ = std::max(farZ, camPos.z);
        }
    }
    if (nearZ >= farZ) {
        return;
    }
    // 留 10% 余量，避免近/远平面附近的顶点被误裁
    nearZ = std::max(1e-3, nearZ * 0.9);
    farZ *= 1.1;

    zBuffer.setNearPlane(nearZ);
    zBuffer.setFarPlane(farZ);

    perspective persp;
    persp.setCamera(cam);
    persp.perspectiveTransform(zBuffer, width, height);
    const mat<4, 4, double> projection = persp.getPerspectiveMatrix();

    viewPort viewport;
    viewport.setWidth(width);
    viewport.setHeight(height);
    viewport.setViewPort();
    const mat<4, 4, double> viewportMatrix = viewport.getViewPortMatrix();

    // 3-1 不做透视除法，用固定比例做正交映射；0.385 让模型高度与透视阶段接近
    const double orthoScale = height * 0.385;

    struct ProjectedVertex {
        double x;
        double y;
        double depth;
    };

    // 把相机空间（3-1）或裁剪空间（3-2 之后）的顶点映射到屏幕
    auto project = [&](const Vec4& p) -> ProjectedVertex {
        if (stage == PipelineStage::ModelView) {
            return ProjectedVertex{
                width * 0.5 + p.x * orthoScale,
                height * 0.5 - p.y * orthoScale,
                (p.z - nearZ) / (farZ - nearZ) * 254.0};
        }

        const double invW = 1.0 / p.w;
        const double ndcX = p.x * invW;
        const double ndcY = p.y * invW;
        const double ndcZ = p.z * invW;

        // 3-2 / 3-3：手动把 NDC 映射到屏幕
        if (stage == PipelineStage::Perspective || stage == PipelineStage::Clipper) {
            return ProjectedVertex{
                (ndcX + 1.0) * 0.5 * width,
                (1.0 - ndcY) * 0.5 * height,
                (ndcZ + 1.0) * 0.5 * 254.0};
        }

        // 3-4：使用视口矩阵完成 NDC 到屏幕的映射
        const Vec4 ndc(ndcX, ndcY, ndcZ, 1.0);
        const Vec4 screen = viewportMatrix * ndc;
        return ProjectedVertex{screen.x, screen.y, screen.z * 254.0};
    };

    auto drawTriangle = [&](const Vec4& p0, const Vec4& p1, const Vec4& p2,
                            const TGAColor& color) {
        // 透视阶段之后的顶点必须位于相机前方，否则透视除法会翻转三角形
        if (stage != PipelineStage::ModelView &&
            (p0.w <= 1e-6 || p1.w <= 1e-6 || p2.w <= 1e-6)) {
            return;
        }
        const ProjectedVertex a = project(p0);
        const ProjectedVertex b = project(p1);
        const ProjectedVertex c = project(p2);
        fillTriangle(a.x, a.y, a.depth,
                     b.x, b.y, b.depth,
                     c.x, c.y, c.depth,
                     framebuffer, zBuffer, color);
    };

    for (int i = 0; i < model.nfaces_V(); ++i) {
        const std::array<int, 3>& face = model.faceVert(i);
        const TGAColor color = faceColor(i);

        if (stage == PipelineStage::ModelView || stage == PipelineStage::Perspective) {
            Vec4 p[3];
            for (int j = 0; j < 3; ++j) {
                const Vec4 camPos = modelViewMatrix * model.vertV(face.at(j)).toVec4();
                p[j] = (stage == PipelineStage::ModelView) ? camPos : projection * camPos;
            }
            drawTriangle(p[0], p[1], p[2], color);
            continue;
        }

        // 3-3 / 3-4：先在裁剪空间做视锥裁剪，再把裁剪后的多边形重新三角化
        std::vector<Vertex> polygon;
        polygon.reserve(3);
        for (int j = 0; j < 3; ++j) {
            const Vec4 camPos = modelViewMatrix * model.vertV(face.at(j)).toVec4();
            polygon.push_back(Vertex{projection * camPos, Vec3{}, Vec2{}, Vec3{}, Vec3{}});
        }

        clipper clip;
        clip.isClipped(polygon);
        const std::vector<std::vector<Vertex>> triangles = clip.triangulation();
        for (const std::vector<Vertex>& tri : triangles) {
            if (tri.size() < 3) {
                continue;
            }
            drawTriangle(tri[0].position, tri[1].position, tri[2].position, color);
        }
    }
}

}  // namespace demo
