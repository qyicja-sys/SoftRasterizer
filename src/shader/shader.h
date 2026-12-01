#pragma once
#include "vec/vec.h"
#include "camera/camera.h"
#include "matrix/matrix.h"
#include "model/model.h"
#include "zbuffer/zbuffer.h"

class IShader {
private:
    const Model &model;
    ZBuffer shadowMap;

    mat<4, 4, double> lightView;
    mat<4, 4, double> lightProjection;
    mat<4, 4, double> lightSpaceMatrix;

    double bias;

public:
    IShader(const Model &model) : model(model) {}

    // 初始化光源空间矩阵
    void setLightMatrix(
        const mat<4, 4, double>& view,
        const mat<4, 4, double>& projection
    );

    // 获取 Shadow Map
    ZBuffer& getShadowMap();

    // 片元坐标转换到光源空间
    Vec4 fragToLightSpace(const Vec4& fragPos, mat<4, 4, double> recoveryMatrix) const;

    // 判断当前片元是否处于阴影中
    bool isInShadow(const Vec4& fragPos) const;

    // 设置阴影偏移
    void setBias(double bias);

    virtual std::pair<bool,TGAColor> fragment(const Vec3 bar) const = 0;

    // 光照计算：默认返回白光（不改变片元颜色），需要光照的派生类覆盖它
    virtual Vec3 calculateLight(camera& cam, Vec3 normalVec, Vec3 fragmentVec) {
        (void)cam;
        (void)normalVec;
        (void)fragmentVec;
        return Vec3(1, 1, 1);
    }
};