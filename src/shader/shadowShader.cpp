#include "shadowShader.h"

ShadowShader& ShadowShader::operator=(const ShadowShader& other) {
    if (this != &other) {
        IShader::operator=(other);      // 先复制基类状态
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
    ZBuffer Map(width, height);
    this->shadowMap = Map;
}

ZBuffer& ShadowShader::getShadowMap() {
    return shadowMap;
}

void ShadowShader::setBias(double bias) {
    this->bias = bias;
}   

Vec4 ShadowShader::fragToLightSpace(const Vec4& fragPos) const {
    // 世界坐标乘光源的 view * projection，得到光源裁剪空间坐标
    return getLight().getLightSpaceMatrix()*fragPos;
}

bool ShadowShader::isInShadow(const Vec4& fragPos) {
    // fragPos 是光源裁剪空间坐标，w <= 0 说明片元在光源背后，不参与阴影判断
    if(fragPos.w <= 0){
        return false;
    }
    // Vec4::xyz() 内部已除以 w，直接得到 NDC，不能再除一次
    Vec3 lightNdc = fragPos.xyz();
    // NDC [-1,1] 转到 shadow map 的像素坐标，图像 y 向下需要翻转
    int x = static_cast<int>((lightNdc.x+1)/2 * shadowMap.getWidth());
    int y = static_cast<int>((1-lightNdc.y)/2 * shadowMap.getHeight());
    unsigned char z = static_cast < unsigned char >(
        std:: clamp ((lightNdc.z + 1.0 ) * 0.5 * 254.0 , 0.0 , 254.0 ));
    // 只读比较：shadow map 里已有更近的片元，说明当前片元被遮挡。
    // 加 bias 抵消 8 位深度量化误差，避免曲面出现自阴影（shadow acne）
    if(z > shadowMap.get(x, y) + bias){
        return true;
    }
    return false;
}

std::pair<bool, TGAColor> ShadowShader::fragment(const Vec3 bar) const {
    // 阴影阶段只写入 shadow map，片元本身不产生颜色
    (void)bar;
    return {false, color};
}