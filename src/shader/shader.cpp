#include "shader/shader.h"
#include "matrix/matrix.h"
#include "zbuffer/zbuffer.h"
#include "vec/vec.h"

ZBuffer& IShader::getShadowMap() {
    return shadowMap;
}

void IShader::setBias(double bias) {
    this->bias = bias;
}

Vec4 IShader::fragToLightSpace(const Vec4& fragPos, mat<4, 4, double> recoveryMatrix) const {
    return recoveryMatrix*fragPos;
}

bool IShader::isInShadow(const Vec4& fragPos) const {
    Vec4 lightPos = fragToLightSpace(fragPos, lightSpaceMatrix);
    ;
}