#include "shadowShader.h"

ShadowShader& ShadowShader::operator=(const ShadowShader& other) {
    if (this != &other) {
        IShader::operator=(other);      // 先复制基类状态
        shadowWidth = other.shadowWidth;
        shadowHeight = other.shadowHeight;
        shadowMap = other.shadowMap;
        shader = other.shader;
        normalMatrix = other.normalMatrix;
        color = other.color;
        bias = other.bias;
    }
    return *this;
}

void ShadowShader::setShadow(const IShader* shadow) {
    this->shader = shadow;
}

void ShadowShader::initShadowMap(int width, int height) {
    shadowWidth = width;
    shadowHeight = height;
    shadowMap.assign(width * height, 1.0f);
}

void ShadowShader::clearShadowMap() {
    std::fill(shadowMap.begin(), shadowMap.end(), 1.0f);
}

static float shadowDepth(double ndcZ) {
    return static_cast<float>((ndcZ + 1.0) * 0.5);
}

void ShadowShader::writeShadowDepth(int x, int y, double ndcZ) {
    if (x < 0 || x >= shadowWidth || y < 0 || y >= shadowHeight ||
        ndcZ < -1.0 || ndcZ > 1.0) return;

    // 阴影遍串行写入，保留离光源最近的深度。
    float& depth = shadowMap[y * shadowWidth + x];
    depth = std::min(depth, shadowDepth(ndcZ));
}

void ShadowShader::setBias(double bias) {
    this->bias = bias;
}   

Vec4 ShadowShader::fragToLightSpace(const Vec4& fragPos) const {
    // 世界坐标乘光源的 view * projection，得到光源裁剪空间坐标
    return getLight().getLightSpaceMatrix()*fragPos;
}

bool ShadowShader::isInShadow(const Vec4& fragPos) const {
    if (fragPos.w <= 0) return false;
    const Vec3 ndc = fragPos.xyz();
    if (std::abs(ndc.x) > 1 || std::abs(ndc.y) > 1 || std::abs(ndc.z) > 1)
        return false;

    const int x = static_cast<int>((ndc.x + 1.0) * 0.5 * shadowWidth);
    const int y = static_cast<int>((1.0 - ndc.y) * 0.5 * shadowHeight);
    if (x >= shadowWidth || y >= shadowHeight) return false;
    return shadowDepth(ndc.z) > shadowMap[y * shadowWidth + x] + bias;
}

std::pair<bool, TGAColor> ShadowShader::fragment(const Vec3 bar) const {
    // 阴影阶段只写入 shadow map，片元本身不产生颜色
    (void)bar;
    return {false, color};
}