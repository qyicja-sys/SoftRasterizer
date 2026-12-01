#pragma once
#include "vec/vec.h"
#include "matrix/matrix.h"

struct Light {
    Vec3 position;
    Vec3 direction;

    Vec3 ambient;
    Vec3 diffuse;
    Vec3 specular;

    double intensity;

    mat<4,4,double> modelMatrix;
};