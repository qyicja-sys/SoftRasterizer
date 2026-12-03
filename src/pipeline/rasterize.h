#pragma once
#include <vector>
#include "tgaimage.h"
#include "matrix/matrix.h"
#include "viewPort.h"
#include "perspective.h"
#include "clipper.h"
#include "modelView.h"
#include "zbuffer/zbuffer.h"
#include "model/model.h"
#include "vec/Vec.h"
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
        ZBuffer zBuffer;
        Model m;
        Light light;

        ShadowShader sShader;
        phongShader pShader;
    public:
        rasterize() : TGAmodelView(), TGAperspective(), TGAclipper(), TGAviewPort(), zBuffer(), m(), light(), sShader(m), pShader(m) {}

        Vec4 rasterizeGetClipVec(Vec4& vec);

        void rasterizeInit(camera& camera, int width, int height);
        void rasterizeSet(camera& camera, modelView modelView, perspective perspective, clipper clipper, viewPort viewPort, ZBuffer zBuffer, Model& model, Light& light);
        void rasterizeSetCamera(camera& camera);
        void rasterizeSetLight(Light& light);
        void rasterizeSetZbuffer(ZBuffer zBuffer);
        void rasterizeSetModel(Model& model);
        void rasterizeSetModelView(camera& camera, Model& model);

        void rasterizeSetShadowShader(ShadowShader& sShader);
        void rasterizeSetPhongShader(phongShader& pShader);

        modelView getModelView() const;


        //单独初始化modelView
        void initModelView(camera& camera, Model& model);
        //获取modelView矩阵
        mat<4,4,double> getModelViewMatrix() const;

        void rasterize_colorMap(const vector<Vertex>& clip, const Material& material, TGAImage& framebuffer);
        // 光源视角光栅化一遍模型，把深度写进 shadow map
        void rasterize_shadowMap(Model& model);
        void rasterize_updateZBuffer(ZBuffer& zBuffer);
        void rasterize_updatePerspective();

        
};
