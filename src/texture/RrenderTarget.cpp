#include "RenderTarget.h"

renderTarget::renderTarget(int width,int height){
    data.resize(width * height);
    this->width = width;
    this->height = height;
}

renderTarget::~renderTarget(){
}

void renderTarget::set(Vec2 uv,double value){
    if(uv.x < 0 || uv.x >= width || uv.y < 0 || uv.y >= height){
        return;
    }
    int index = uv.x + uv.y * width;
    data[index] = AO;
}

const double& renderTarget::get(Vec2 uv) const{
    if(uv.x < 0 || uv.x >= width || uv.y < 0 || uv.y >= height){
        return 0.0;
    }
    int index = uv.x + uv.y * width;
    return data[index];
}
