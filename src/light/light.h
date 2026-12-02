#pragma once
#include "vec/vec.h"
#include "matrix/matrix.h"
#include "pipeline/modelView.h"
#include "camera/camera.h"

struct Light {
    Vec3 ambient;
    Vec3 diffuse;
    Vec3 specular;

    double intensity;

    Vec3 lightDir = normalize(Vec3(-1, -1, -1));
    Vec3 eye = Vec3(0, 0, 0);
    Vec3 target = lightDir;
    Vec3 up = Vec3(0, 1, 0);
    Vec3 rotation = Vec3(0, 0, 0);

    modelView lightView;
    mat<4, 4, double> lightProjection;

    bool initLightView(){
        camera cam(eye, target, up, rotation);
        lightView.lookat(cam);

    }

    mat<4, 4, double> getLightSpaceMatrix() const {
        return lightProjection * lightView;
    }
};