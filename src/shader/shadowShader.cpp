#include "shadowShader.h"

ZBuffer& ShadowShader::getShadowMap() {
    return shadowMap;
}

void ShadowShader::setBias(double bias) {
    this->bias = bias;
}   

Vec4 ShadowShader::fragToLightSpace(const Vec4& fragPos) const {
    return getRecoveryMatrix()*fragPos;
}

bool ShadowShader::isInShadow(const Vec4& fragPos) {
    Light light = getLight();
    Vec4 lightPos = light.getLightSpaceMatrix() * fragToLightSpace(fragPos);
    ;
}