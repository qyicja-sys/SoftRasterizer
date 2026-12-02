#pragma once
#include "shader/shader.h"
#include "vec/vec.h"
#include "camera/camera.h"
#include "matrix/matrix.h"
#include "zbuffer/zbuffer.h"
#include "pipeline/rasterize.h"
#include <iostream>
#include <string>
#include <vector>
#include <algorithm>
#include <cmath>

class ShadowShader : public IShader {
private:
    ZBuffer shadowMap;
    const IShader* shader;
    const Model &model;
    mat<3,3,double> normalMatrix = model.getNormalMatrix();
    TGAColor color = {};
    double bias;

public:
    ShadowShader(const Model &model) : IShader(model), model(model) {}
    void setShadow(const IShader* shadow);

    ZBuffer& getShadowMap();
    // 片元坐标转换到光源空间
    Vec4 fragToLightSpace(const Vec4& fragPos) const;
    // 判断当前片元是否处于阴影中
    bool isInShadow(const Vec4& fragPos);
    // 设置阴影偏移
    void setBias(double bias);

    std::pair<bool,TGAColor> fragment(const Vec3 bar) const;

    
};