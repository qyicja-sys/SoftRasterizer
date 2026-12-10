#pragma once
#include "buffer/gbuffer.h"
#include "Vec.h"
#include "matrix/matrix.h"
#include "perspective.h"
#include "viewPort.h"
#include "TangentSpace.h"
#include "utility.h"
#include "render/render.h"
#include <vector>
#include <cmath>

class SSAO{
    private:
        Render& render;   // 引用外部已创建的渲染器，不必持有副本
        GBuffer gBuffer;
        TangentSpace tangentSpaceBuffer;

        int sampleCount = 16;//采样点数量
        double radius = 0.1f;//采样半径
        double bias = 0.3;
        //mat<4,4,double> viewMatrix;
    public:
        SSAO(Render& render, GBuffer gBuffer, TangentSpace tangentSpaceBuffer);
        ~SSAO();

        void setGBuffer(const GBuffer& gBuffer);
        void setTangentSpaceBuffer(const TangentSpace& tangentSpaceBuffer);

        std::vector<Vec3> calculateKernelScale();
        void calculateAO(Vec2 uv, perspective& projection, viewPort& viewPortMatrix);
};
