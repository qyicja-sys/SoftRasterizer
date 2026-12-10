#pragma once
#include "camera/camera.h"
#include "model/model.h"
#include "pipeline/rasterize.h"
#include "texture/RenderTarget.h"
#include "scene/scene.h"
#include "tgaimage.h"
#include "buffer/buffer.h"

// 渲染器：负责把场景中的模型绘制到帧缓冲
class Render {
    private:
        int width;
        int height;
        Buffer zBuffer;        // 所有模型共用的深度缓冲
        rasterize rasterizer;  // 光栅化管线

        renderTarget aoTexture;
        renderTarget blurTexture;

        // 统计所有模型在相机空间的深度范围，保证多模型使用同一套深度映射
        void computeDepthRange(const Scene& scene, camera& cam);

        // 场景级准备：光照，以及把所有模型累积到同一张 shadow map
        void prepareScene(const Scene& scene);

        // 单个模型的渲染准备：着色器与管线状态
        void prepare(const Model& model, camera& cam);

        // 绘制单个模型的所有三角面
        void draw(const Model& model, TGAImage& framebuffer);

    public:
        Render(int width, int height);

        // 把整个场景渲染到帧缓冲
        void render(const Scene& scene, camera& cam, TGAImage& framebuffer);

        void setAO(Vec2 uv,double AO);
        const double& getAO(Vec2 uv) const;
};
