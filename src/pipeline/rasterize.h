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

class rasterize{
    private:
        camera TGAcamera;
        modelView TGAmodelView;
        perspective TGAperspective;
        clipper TGAclipper;
        viewPort TGAviewPort;
        Buffer zBuffer;
        GBuffer gBuffer;        // 屏幕可见片元的几何属性
        Model m;
        Light light;

        ShadowShader sShader;
        phongShader pShader;
    public:
        rasterize() : TGAmodelView(), TGAperspective(), TGAclipper(), TGAviewPort(), zBuffer(), gBuffer(), m(), light(), sShader(m), pShader(m) {}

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

        modelView getModelView() const;


        //单独初始化modelView
        void initModelView(camera& camera, Model& model);
        //获取modelView矩阵
        mat<4,4,double> getModelViewMatrix() const;

        void rasterize_colorMap(const vector<Vertex>& clip, const Material& material, TGAImage& framebuffer);
        // 光源视角光栅化一遍模型，把深度写进 shadow map
        // clear 为 true 时先清空；多模型共用一张 shadow map 时后续模型传 false
        void rasterize_shadowMap(const Model& model, bool clear = true);
        void rasterize_updateZBuffer(Buffer& zBuffer);
        // 每帧渲染前清空 G-Buffer，多模型会累积写入同一屏
        void rasterizeClearGBuffer();
        GBuffer& getGBuffer();
        void rasterize_updatePerspective();

        
};
