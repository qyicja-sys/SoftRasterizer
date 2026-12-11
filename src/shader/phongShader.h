#pragma once
#include "shader/shader.h"
#include "geometry/vec/Vec.h"
#include "camera/camera.h"
#include "geometry/matrix/matrix.h"
#include "buffer/buffer.h"
#include "render/renderer.h"
#include <iostream>
#include <string>
#include <vector>
#include <algorithm>
#include <cmath>

// rasterize.h 会反向包含本头文件，这里用前向声明打破循环依赖，
// 成员函数参数只需要引用，无需完整类型。
class rasterize;

class phongShader : public IShader {
private:
    const IShader* shader = nullptr;
    const Model &model;
    renderer& render;
    mat<3,3,double> normalMatrix = model.getNormalMatrix();
    TGAColor color = {};
    bool useSpecular = true;  // 阶段 5-1 起关闭高光，只保留 diffuse 材质
    bool useSSAO = true;      // 阶段 6 之前关闭 SSAO

public:
    phongShader(const Model &model, renderer& render) : IShader(model), model(model), render(render) {}
    // 含 const Model& 引用成员导致隐式拷贝赋值被删除，这里显式实现，
    // 保证 rasterizeSetPhongShader 能够正常赋值使用。
    phongShader& operator=(const phongShader& other);
    void setShadow(const IShader* shadow);
    // 分阶段渲染开关：高光与 SSAO 是否参与光照
    void setRenderOptions(bool specular, bool ssao);

    std::pair<bool,TGAColor> fragment(const Vec3 bar) const;

    // screenPos 是屏幕像素坐标，用来查询 SSAO 模糊贴图（不是纹理 UV）
    Vec3 calculateLight(camera& camera, Vec3 normalVec, Vec3 fragmentVec, Vec2 screenPos, bool isShadow) override;

    Vec4 vertex(const int vert, rasterize& TGArasterize) const;
};