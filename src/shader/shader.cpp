#include "shader/shader.h"
#include "geometry/matrix/matrix.h"
#include "buffer/buffer.h"
#include "geometry/vec/Vec.h"



void IShader::setRecoveryMatrix(const mat<4, 4, double>& recoveryMatrix) {
    this->recoveryMatrix = recoveryMatrix;
}

mat<4, 4, double> IShader::getRecoveryMatrix() const {
    return recoveryMatrix;
}

void IShader::setLight(const Light& light) {
    this->light = light;
}

Light& IShader::getLight() {
    return light;
}

const Light& IShader::getLight() const {
    return light;
}
