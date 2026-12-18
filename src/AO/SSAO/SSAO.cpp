#include "profiler/Profiler.h"
#include "SSAO.h"
#include <algorithm>
#include <cstdlib>

namespace {
constexpr int kSampleCount = 16;  // 每像素采样数
constexpr double kRadius = 0.5;   // 世界空间采样半径
constexpr double kBias = 0.02;    // NDC 深度比较偏移，抑制自遮挡
}

double SSAO::smoothstep(double edge0, double edge1, double x)
{
    double t = std::clamp(
        (x - edge0) / (edge1 - edge0),
        0.0,
        1.0
    );

    return t * t * (3.0 - 2.0 * t);
}

SSAO::SSAO(renderer& render, GBuffer& gBuffer, int width, int height)
    : width(width), height(height), render(render), gBuffer(gBuffer){
    // 半球采样核只生成一次：方向随机，长度随 i 增大逐渐靠近片元
    for (int i = 0; i < kSampleCount; i++){
        Vec3 s(2.0 * std::rand() / RAND_MAX - 1.0,
               2.0 * std::rand() / RAND_MAX - 1.0,
               (double)std::rand() / RAND_MAX);
        if (s.magnitude() < 1e-6) s = Vec3(0, 0, 1);
        s = normalize(s) * ((double)std::rand() / RAND_MAX);
        double t = i / (double)kSampleCount;
        kernel.push_back(s * (0.1 + 0.9 * t * t));
    }
}

SSAO::~SSAO() = default;

// 由归一化法线构造一组正交基（T、B 与 N 两两垂直）
void SSAO::buildBasis(const Vec3& N, Vec3& T, Vec3& B) const{
    Vec3 helper = std::fabs(N.z) < 0.999 ? Vec3(0, 0, 1) : Vec3(1, 0, 0);
    T = normalize(crossProduct(helper, N));
    B = crossProduct(N, T);
}

// 逐像素计算 AO：把半球采样点转到世界空间，再投影回屏幕与 G-Buffer 深度比较
void SSAO::calculateAO(const mat<4,4,double>& viewMatrix,
                       const mat<4,4,double>& projectionMatrix,
                       const mat<4,4,double>& viewPortMatrix){
    if (width <= 0 || height <= 0) return;

    // AO 先全部置 1：背景或没有片元的像素保持“不受遮蔽”
    for (int y = 0; y < height; y++){
        for (int x = 0; x < width; x++){
            render.setAO(Vec2(x, y), 1.0);
        }
    }

#pragma omp parallel for
    for (int y = 0; y < height; y++){
        for (int x = 0; x < width; x++){
            Vec3 P = gBuffer.getPosition(x, y);
            Vec3 N = gBuffer.getNormal(x, y);
            if (N.magnitude() < 1e-6) continue;  // 背景像素没有法线
            N = normalize(N);

            Vec3 T, B;
            buildBasis(N, T, B);

            if constexpr (perf::enabled) perf::stats.samples += kSampleCount;
            double occluded = 0;
            for (int i = 0; i < kSampleCount; i++){
                Vec3 samplePos = P + (T * kernel[i].x + B * kernel[i].y + N * kernel[i].z) * kRadius;
                Vec4 clip = projectionMatrix * (viewMatrix * samplePos.toVec4());
                if (clip.w <= 0) continue;  // 采样点落到相机后方
                Vec4 ndc = clip / clip.w;
                Vec2 screen = (viewPortMatrix * ndc).getScreenCoord();
                // NDC 深度越大越远，采样点落在可见表面后方且深度差超过偏移量时才计入遮挡
                const double sceneDepth = gBuffer.getDepth((int)screen.x, (int)screen.y);
                Vec3 scenePos = gBuffer.getPosition((int)screen.x, (int)screen.y);
                double distance = (P - scenePos).magnitude();
                double rangeCheck = smoothstep(
                    0.0,
                    1.0,
                    kRadius / std::max(distance, 1e-6)
                );
                if (ndc.z > sceneDepth + kBias) occluded+=rangeCheck;
            }

            render.setAO(Vec2(x, y), 1.0 - occluded / (double)kSampleCount);
        }
    }
}

// 高斯模糊 AO 贴图，防止噪声太多
void SSAO::GaussianBlur(){
    for (int y = 0; y < height; y++){
        for (int x = 0; x < width; x++){
            double sum = 0.0;
            for (int i = -1; i <= 1; i++){
                for (int j = -1; j <= 1; j++){
                    int nx = std::clamp(x + i, 0, width - 1);
                    int ny = std::clamp(y + j, 0, height - 1);
                    sum += render.getAO(Vec2(nx, ny));
                }
            }
            render.setBlur(Vec2(x, y), sum / 9.0);
        }
    }
}
