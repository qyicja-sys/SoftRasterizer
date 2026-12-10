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
    data[index] = value;
}

const double& renderTarget::get(Vec2 uv) const{
    // 越界时返回静态常量，避免返回局部临时量的引用
    static const double outOfRange = 0.0;
    if(uv.x < 0 || uv.x >= width || uv.y < 0 || uv.y >= height){
        return outOfRange;
    }
    int index = uv.x + uv.y * width;
    return data[index];
}
