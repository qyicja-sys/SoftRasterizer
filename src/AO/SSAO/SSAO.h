#pragma once
#include "buffer/gbuffer.h"
#include "geometry/vec/Vec.h"
#include "geometry/matrix/matrix.h"
#include "render/renderer.h"
#include <vector>

// 屏幕空间环境光遮蔽：基于 G-Buffer 逐像素计算 AO，再高斯模糊。
// 结果写入外部 renderer，必须在正式着色前调用（着色器会读取模糊后的 AO）。
class SSAO{
    private:
        int width, height;
        renderer& render;          // 与着色器共享的 AO/模糊缓冲区
        GBuffer& gBuffer;          // 只读引用，避免整屏数据拷贝
        std::vector<Vec3> kernel;  // 半球采样核，构造时生成一次

        // 由世界法线构造正交基，把采样核从切线空间转到世界空间
        void buildBasis(const Vec3& normal, Vec3& T, Vec3& B) const;
        double smoothstep(double edge0, double edge1, double x);

    public:
        SSAO(renderer& render, GBuffer& gBuffer, int width, int height);
        ~SSAO();

        // 逐像素计算 AO；view/projection/viewPort 必须与 G-Buffer 使用同一套矩阵
        void calculateAO(const mat<4,4,double>& viewMatrix,
                         const mat<4,4,double>& projectionMatrix,
                         const mat<4,4,double>& viewPortMatrix);
        // 3x3 均值模糊，抹平随机采样带来的噪点
        void GaussianBlur();
};
