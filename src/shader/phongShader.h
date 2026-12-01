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

class phongShader : public IShader {
private:
    const IShader* shader;
    const Model &model;
    mat<3,3,double> normalMatrix = model.getNormalMatrix();
    TGAColor color = {};

public:
    phongShader(const Model &model) : IShader(model), model(model) {}
    void setShadow(const IShader* shadow);

    std::pair<bool,TGAColor> fragment(const Vec3 bar) const;

    Vec3 calculateLight(camera& camera, Vec3 normalVec, Vec3 fragmentVec) override;

    Vec4 vertex(const int vert, rasterize& TGArasterize) const;
};