#include "buffer/gbuffer.h"
#include <limits>

// 深度初值取 double 最大值，表示该像素还没有被任何可见片元写入
namespace {
constexpr double kDepthInit = std::numeric_limits<double>::max();
}

GBuffer::GBuffer(int width, int height) {
    resize(width, height);
}

void GBuffer::resize(int width, int height) {
    // 尺寸没变时保留已写入的片元数据（多模型共用同一屏 G-Buffer）
    if (this->width == width && this->height == height) {
        return;
    }
    this->width = width;
    this->height = height;
    clear();
}

void GBuffer::clear() {
    positionBuffer.assign(width * height, Vec3());
    normalBuffer.assign(width * height, Vec3());
    depthBuffer.assign(width * height, kDepthInit);
}

int GBuffer::getWidth() const {
    return width;
}

int GBuffer::getHeight() const {
    return height;
}

void GBuffer::setRecoveryMatrix(const mat<4,4,double>& matrix) {
    recoveryMatrix = matrix;
}

void GBuffer::setPosition(int x, int y, double ndcZ) {
    // 屏幕外的像素没有片元，直接忽略，避免下标越界
    if (x < 0 || x >= width || y < 0 || y >= height) {
        return;
    }
    // 视口矩阵把 NDC 深度映射到 [0,1]：screenZ = (ndcZ + 1) / 2；
    // 乘恢复矩阵后 xyz() 内部完成透视除法，得到世界空间位置
    Vec4 screenPos(x, y, (ndcZ + 1.0) * 0.5, 1.0);
    positionBuffer[y * width + x] = (recoveryMatrix * screenPos).xyz();
}

void GBuffer::setNormal(int x, int y, const Vec3& normal) {
    if (x < 0 || x >= width || y < 0 || y >= height) {
        return;
    }
    normalBuffer[y * width + x] = normal;
}

void GBuffer::setDepth(int x, int y, double depth) {
    if (x < 0 || x >= width || y < 0 || y >= height) {
        return;
    }
    depthBuffer[y * width + x] = depth;
}

Vec3 GBuffer::getPosition(int x, int y) const {
    // 屏幕外或未写入的像素没有位置信息，返回零向量
    if (x < 0 || x >= width || y < 0 || y >= height) {
        return Vec3();
    }
    return positionBuffer[y * width + x];
}

Vec3 GBuffer::getNormal(int x, int y) const {
    if (x < 0 || x >= width || y < 0 || y >= height) {
        return Vec3();
    }
    return normalBuffer[y * width + x];
}

double GBuffer::getDepth(int x, int y) const {
    // 屏幕外像素返回“最远”初值，与 Buffer 的处理保持一致
    if (x < 0 || x >= width || y < 0 || y >= height) {
        return kDepthInit;
    }
    return depthBuffer[y * width + x];
}
