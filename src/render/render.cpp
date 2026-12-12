#include "render/render.h"
#include "light/light.h"
#include "pipeline/clipper.h"
#include "pipeline/modelView.h"
#include "shader/phongShader.h"
#include "shader/shadowShader.h"
#include "vertex/vertex.h"
#include <algorithm>
#include <iostream>
#include <limits>
#include <vector>

Render::Render(int width, int height)
    : width(width), height(height), zBuffer(width, height), rasterizer() {}

void Render::render(const Scene& scene, camera& cam, TGAImage& framebuffer,
                    const RenderOptions& renderOptions) {
    // 保存本帧的效果开关，prepare/draw 阶段统一使用
    options = renderOptions;

    // 每次渲染前清空深度缓冲，并重置深度范围
    zBuffer.clear();
    zBuffer.setNearPlane(std::numeric_limits<float>::max());
    zBuffer.setFarPlane(0.0f);

    // 先统计整个场景的深度范围，再逐个模型渲染
    computeDepthRange(scene, cam);

    // 光源与阴影贴图一起准备；关闭阴影时 prepareScene 内部只设置光源
    prepareScene(scene);

    // 深度缓冲只在渲染前同步一次：若每个模型都重新同步，
    // 会把前一个模型写入的深度覆盖掉，后渲染的模型就会盖住先渲染的模型
    rasterizer.rasterizeSetZbuffer(zBuffer);

    // 第一遍：G-Buffer 预渲染。SSAO 需要整屏可见片元的几何信息，
    // 所以和 shadow map 一样必须先跑完；关闭 SSAO 时整遍跳过
    if (options.useSSAO) {
        bool clearGBuffer = true;
        for (const Model& model : scene.getModels()) {
            prepare(model, cam);
            rasterizer.rasterize_gBufferPass(model, model.getMaterial(), clearGBuffer);
            clearGBuffer = false;
        }

        // 基于完整 G-Buffer 计算 SSAO，结果写进 rasterizer 内部的 renderer；
        // 正式着色时 phongShader 会从同一份数据读取模糊后的 AO
        rasterizer.rasterize_SSAO();
    }

    // 第二遍：正式着色
    for (const Model& model : scene.getModels()) {
        prepare(model, cam);
        draw(model, framebuffer);
    }
}

void Render::computeDepthRange(const Scene& scene, camera& cam) {
    for (const Model& model : scene.getModels()) {
        // 相机空间 z 本身只有很小的范围，必须归一化到 [0,254]，
        // 否则深度转成 unsigned char 后只剩两三个灰度级
        modelView view;
        view.lookat(cam, model);
        mat<4, 4, double> mv = view.getModelViewMatrix();

        for (int i = 0; i < model.nverts_V(); i++) {
            float z = (mv * model.vertV(i).toVec4()).z;
            // 只统计相机前方的顶点（相机空间 z > 0）
            if (z > 0) {
                zBuffer.setNearPlane(std::min(zBuffer.getNearPlane(), z));
                zBuffer.setFarPlane(std::max(zBuffer.getFarPlane(), z));
            }
        }
    }
}

void Render::prepareScene(const Scene& scene) {
    const std::vector<Model>& models = scene.getModels();
    if (models.empty()) {
        return;
    }

    // 光源由整个场景共享；放在相机上前方（相机在 (-1,0,2)），
    // 让朝向相机的正面受光，同时保留一点侧光角度产生明暗层次
    Light light;
    light.setLight(options.lightPosition, Vec3(0.7, 0.7, 0.7), Vec3(1.0, 1.0, 1.0), Vec3(1.0, 1.0, 1.0));

    // 关闭阴影的阶段只需要光源本身，后面的投影与 shadow map 全部跳过
    if (!options.useShadow) {
        rasterizer.rasterizeSetLight(light);
        return;
    }

    light.setType("spot");          // 初始化光源投影矩阵，否则 lightSpaceMatrix 全为零
    light.setTarget(Vec3(0, 0, 0)); // 光源朝向模型中心，避免默认方向偏离模型
    light.initLightView();

    // 按场景在光源空间的深度范围收紧投影 near/far。
    // 默认 0.1~100 范围量化到 8 位深度后，模型与地面的深度差异只剩 1~2 级，
    // bias 会把所有投影阴影都抹掉。
    double minZ = std::numeric_limits<double>::max();
    double maxZ = 0.0;
    mat<4, 4, double> lightSpace = light.getLightSpaceMatrix();
    for (const Model& model : models) {
        for (int i = 0; i < model.nverts_V(); i++) {
            Vec3 world = (model.getModelMatrix() * model.vertV(i).toVec4()).toVec3();
            // 投影矩阵第四行是 {0,0,1,0}，因此裁剪空间 w 就是光源空间深度
            double z = (lightSpace * Vec4(world.x, world.y, world.z, 1.0)).w;
            if (z > 0) {
                minZ = std::min(minZ, z);
                maxZ = std::max(maxZ, z);
            }
        }
    }
    if (minZ < maxZ) {
        // 留 10% 余量，避免边界顶点被近/远平面裁掉
        light.setSpotLight(90.0, 1.0, minZ * 0.9, maxZ * 1.1);
        light.setLightProjection_spot();
    }
    rasterizer.rasterizeSetLight(light);

    // 阴影深度写入只依赖模型矩阵，不依赖材质，用任意一个模型构造即可
    ShadowShader shadowShader(models.front());
    shadowShader.initShadowMap(width, height);
    shadowShader.setBias(2.0); // 抵消 8 位深度量化误差
    rasterizer.rasterizeSetShadowShader(shadowShader);

    // 所有模型依次写入同一张 shadow map，第一个模型清空，后面的模型累积深度
    bool clear = true;
    for (const Model& model : models) {
        rasterizer.rasterize_shadowMap(model, clear);
        clear = false;
    }
}

void Render::prepare(const Model& model, camera& cam) {
    // 每个模型材质不同，需要独立的 Phong 着色器；
    // 阴影贴图已在 prepareScene 中建好，这里不能再重建
    // 着色器持有 rasterize 内部的 renderer 引用，保证和 SSAO 读写同一份数据
    phongShader shader(model, rasterizer.getRenderer());
    rasterizer.rasterizeSetPhongShader(shader);
    // 着色器被重新赋值后，同步本帧的效果开关（高光/SSAO 等）
    rasterizer.rasterizeSetRenderOptions(options);

    rasterizer.rasterizeSetModel(model);
    rasterizer.rasterizeSetCamera(cam);
    rasterizer.rasterizeInit(cam, width, height);
}

void Render::draw(const Model& model, TGAImage& framebuffer) {
    // 遍历模型里的每个三角形面
    // face(i) 返回的是 3 个“顶点下标”，不是坐标；
    // 必须再用 vert(下标) 查表，才能拿到真正的 3D 坐标
    for (int i = 0; i < model.nfaces_V(); i++) {
        phongShader shader(model, rasterizer.getRenderer());
        const std::array<int, 3> modelFace = model.faceVert(i);       // 顶点下标
        const std::array<int, 3> modelNormalFace = model.faceNormal(i); // 法线下标
        const std::array<int, 3> modelTexFace = model.faceTex(i);     // 纹理坐标下标

        std::vector<Vertex> clip;

        // 把三角形的 3 个顶点转换到裁剪空间，并带上世界坐标与法线
        for (int j = 0; j < 3; j++) {
            int index1 = modelFace.at(j);
            int index2 = modelNormalFace.at(j);
            int index3 = modelTexFace.at(j);

            // 模型空间 -> 世界空间
            Vec3 world = (model.getModelMatrix() * model.vertV(index1).toVec4()).toVec3();
            Vec3 normal = (model.getNormalMatrix() * model.vertN(index2));

            Vertex v = {shader.vertex(index1, rasterizer), model.vertN(index2), model.vertT(index3), world, normal};
            clip.push_back(v);
        }

        // 视锥裁剪，再把裁剪后的多边形重新三角化
        clipper clipPolygon;
        clipPolygon.isClipped(clip);
        vector<vector<Vertex>> ready_rasterize_face = clipPolygon.triangulation();

        const Material& modelMaterial = model.getMaterial();
        for (size_t k = 0; k < ready_rasterize_face.size(); k++) {
            rasterizer.rasterize_colorMap(ready_rasterize_face[k], modelMaterial, framebuffer);
        }
    }
}


const Buffer& Render::depthBuffer() const {
    // 光栅化器内部持有 zBuffer 的副本，实际写入的深度在那里
    return rasterizer.getZBuffer();
}

//---------------------------------------------------------------------------------------------------------

