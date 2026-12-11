#include "renderer.h"

void renderer::setAO(Vec2 uv,double AO){
    aoTexture.set(uv, AO);
}

const double& renderer::getAO(Vec2 uv) const{
    return aoTexture.get(uv);
}

void renderer::setBlur(Vec2 uv,double blur){    
    blurTexture.set(uv, blur);
}
const double& renderer::getBlur(Vec2 uv) const{
    return blurTexture.get(uv);
}