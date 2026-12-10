#pragma once
#include "geometry/matrix/matrix.h"
#include "geometry/vec/Vec.h"
#include "camera/camera.h"

// Model 仅以引用形式出现在接口中，前置声明即可
class Model;

class modelView{
    private:
        mat<4,4,double> modelViewMatrix;

    public:
        modelView() : modelViewMatrix() {}
        void lookat(const camera& cam, const Model& model);
        void lookat(const camera& cam);
        mat<4,4,double> getModelViewMatrix() const;
};


