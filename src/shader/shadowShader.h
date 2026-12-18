#pragma once
#include "shader/shader.h"
#include "geometry/vec/Vec.h"
#include "camera/camera.h"
#include "geometry/matrix/matrix.h"

#include <iostream>
#include <string>
#include <vector>
#include <algorithm>
#include <cmath>

class ShadowShader : public IShader {
private:
    int shadowWidth = 0;
    int shadowHeight = 0;
    std::vector<float> shadowMap; // 光源 NDC 深度映射至 [0, 1]
    const IShader* shader = nullptr;
    const Model &model;
    mat<3,3,double> normalMatrix = model.getNormalMatrix();
    TGAColor color = {};
    double bias = 0.0035;

public:
    ShadowShader(const Model &model) : IShader(model), model(model) {}
    // 含 const Model& 引用成员导致隐式拷贝赋值被删除，这里显式实现，
    // 保证 rasterizeSetShadowShader 能够正常赋值使用。
    ShadowShader& operator=(const ShadowShader& other);
    void setShadow(const IShader* shadow);

    void initShadowMap(int width, int height);
    int getShadowWidth() const { return shadowWidth; }
    int getShadowHeight() const { return shadowHeight; }
    void clearShadowMap();
    void writeShadowDepth(int x, int y, double ndcZ);
    // 片元坐标转换到光源空间
    Vec4 fragToLightSpace(const Vec4& fragPos) const;
    // 判断当前片元是否处于阴影中
    bool isInShadow(const Vec4& fragPos) const;
    // 设置 [0, 1] 深度空间中的阴影偏移
    void setBias(double bias);

    std::pair<bool,TGAColor> fragment(const Vec3 bar) const;

    
};