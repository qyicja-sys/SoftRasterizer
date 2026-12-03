#include "light.h"
#include <cmath>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

void Light::setType(const std::string& type) {
    if(type=="spot"){
        this->type = type;
        setSpotLight(90.0, 1.0, 0.1, 100.0);
        setLightProjection_spot();
    }
}

bool Light::initLightView() {
    camera cam;
    cam.setPosition(position);
    cam.setCenter(target);
    cam.setUp(up);
    cam.setRotation(rotation);
    lightView.lookat(cam);
    return true;
}

mat<4, 4, double> Light::getLightSpaceMatrix() const {
    return lightProjection * lightView.getModelViewMatrix();
}

void Light::setSpotLight(const double fov, const double aspect, const double nearPlane, const double farPlane) {
    spotLight.fov = fov;
    spotLight.aspect = aspect;
    spotLight.nearPlane = nearPlane;
    spotLight.farPlane = farPlane;
}

void Light::setLightProjection_spot() {
    // spotLight.fov 以角度保存，tan 前先转成弧度
    double q = 1/tan(spotLight.fov * M_PI / 180.0 / 2.0);
    double a = static_cast<double>(spotLight.aspect);
    double N = spotLight.nearPlane;
    double F = spotLight.farPlane;

    lightProjection = mat<4,4,double>{{q/a,0,0,0}, {0,q,0,0}, {0,0,(N+F)/(F-N),-2*N*F/(F-N)}, {0,0,1,0}};
}


