#pragma once
#include <vector>
#include "tgaimage.h"
#include "geometry/matrix/matrix.h"
#include "viewPort.h"
#include "perspective.h"
#include "clipper.h"
#include "modelView.h"
#include "buffer/buffer.h"
#include "buffer/gbuffer.h"
#include "model/model.h"
#include "geometry/vec/Vec.h"
#include "camera/camera.h"
#include "vertex/vertex.h"
#include "texture/Texture.h"
#include "shader/shader.h"
#include "shader/shadowShader.h"
#include "shader/phongShader.h"
#include "render/renderOptions.h"

class rasterize{
    private:
        camera TGAcamera;
        modelView TGAmodelView;
        perspective TGAperspective;
        clipper TGAclipper;
        viewPort TGAviewPort;
        Buffer zBuffer;
        Buffer gDepth;          // G-Buffer 预渲染专用深度，避免覆盖正式渲染的 zBuffer
        GBuffer gBuffer;        // 屏幕可见片元的几何属性
        mat<4,4,double> viewMatrix;  // 纯视图矩阵（不含模型矩阵），供 SSAO 投影世界坐标
        Model m;
        Light light;

        ShadowShader sShader;
        renderer renderT;   // SSAO 与所有着色器共享的 AO/模糊缓冲区
        phongShader pShader;
        RenderOptions renderOptions;  // 分阶段渲染开关
    public:
        rasterize() : TGAmodelView(), TGAperspective(), TGAclipper(), TGAviewPort(), zBuffer(), gBuffer(), m(), light(), sShader(m), renderT(), pShader(m, renderT) {}

        Vec4 rasterizeGetClipVec(Vec4& vec);

        void rasterizeInit(camera& camera, int width, int height);
        void rasterizeSet(camera& camera, modelView modelView, perspective perspective, clipper clipper, viewPort viewPort, Buffer zBuffer, Model& model, Light& light);
        void rasterizeSetCamera(camera& camera);
        void rasterizeSetLight(Light& light);
        void rasterizeSetZbuffer(Buffer zBuffer);
        void rasterizeSetModel(const Model& model);
        void rasterizeSetModelView(camera& camera, const Model& model);

        void rasterizeSetShadowShader(ShadowShader& sShader);
        void rasterizeSetPhongShader(phongShader& pShader);
        // 同步分阶段渲染开关；会同时更新当前 phongShader 的高光/SSAO 设置
        void rasterizeSetRenderOptions(const RenderOptions& options);

        modelView getModelView() const;


        //单独初始化modelView
        void initModelView(camera& camera, Model& model);
        //获取modelView矩阵
        mat<4,4,double> getModelViewMatrix() const;

        void rasterize_colorMap(const vector<Vertex>& clip, const Material& material, TGAImage& framebuffer);
        // 光源视角光栅化一遍模型，把深度写进 shadow map
        // clear 为 true 时先清空；多模型共用一张 shadow map 时后续模型传 false
        void rasterize_shadowMap(const Model& model, bool clear = true);
        // G-Buffer 预渲染：只做深度测试并记录可见片元的位置/法线/深度，不做光照。
        // SSAO 需要完整 G-Buffer，因此必须像 shadow map 一样在正式着色前先执行一遍。
        // clear 为 true 时清空 G-Buffer 与预渲染深度；多模型共用一屏时只有首个模型传 true。
        void rasterize_gBufferPass(const Model& model, const Material& material, bool clear = true);
        // SSAO 预渲染：基于完整 G-Buffer 计算环境光遮蔽并做模糊，
        // 结果写入内部 renderer，供 phongShader 正式着色时读取。
        void rasterize_SSAO();
        // 暴露内部 renderer：SSAO 与所有着色器必须读写同一份 AO/模糊数据
        renderer& getRenderer();
        void rasterize_updateZBuffer(Buffer& zBuffer);
        // 只读访问正式着色使用的那份深度缓冲：演示程序把它并排输出到视频右侧
        const Buffer& getZBuffer() const;
        // 每帧渲染前清空 G-Buffer，多模型会累积写入同一屏
        void rasterizeClearGBuffer();
        GBuffer& getGBuffer();
        void rasterize_updatePerspective();

        
};
