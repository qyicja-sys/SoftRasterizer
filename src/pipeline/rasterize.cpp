#include "rasterize.h"
#include "AO/SSAO/SSAO.h"
#include "geometry/matrix/matrix.h"
#include "camera/camera.h"
#include "clipper.h"
#include "modelView.h"
#include "viewPort.h"
#include "perspective.h"
#include "buffer/buffer.h"
#include "model/model.h"
#include "geometry/vec/Vec.h"
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <vector>
#include <cmath>
#include "texture/Texture.h"

//计算边函数
double line_function(double Ax, double Ay, double Bx, double By, double x, double y) {
    return (Bx - Ax) * (y - Ay) - (By - Ay) * (x - Ax);
}

//计算三角形有向面积(平行四边形，需要除以二，这里没有除是方便其它使用)
// 参数必须用 double：屏幕坐标是 double，若用 int 会截断，
// 边长不足 1 像素的细长三角形截断后三点重合，面积为 0，
// 重心坐标出现 0/0=NaN，深度被强转成 0，表现为深度图上的白色噪点。
static double signed_triangle_area(double x, double y, double bx, double by, double cx, double cy) {
    return .5*((by-y)*(bx+x) + (cy-by)*(cx+bx) + (y-cy)*(x+cx));
}

//三个点的叉积计算
static int cross_product(int ax, int ay, int bx, int by, int cx, int cy) {
    return (bx-ax)*(cy-ay) - (by-ay)*(cx-ax);
}

//判断边是否为顶部左侧
// 注意：屏幕坐标原点在左上角、y 轴向下；且 line_function 调用时把 (x,y) 放在了前两位，
// 使边函数符号与常规 cross(B-A, P-A) 相反（三角形内部点满足 E > 0，见 insideEdge）。
// 在该符号约定下推导：
//   水平边 dy == 0：E = (Y-Py)(Bx-Ax)，内部在下方(Py>Y)要求 dx < 0  => top edge
//   垂直边 dx == 0：E = (X-Px)(Ay-By)，内部在右侧(Px>X)要求 dy > 0  => left edge
// 因此 top-left 的正确条件应是 dy > 0 或 (dy == 0 && dx < 0)，与常见 y 向上写法相反。
bool isTopLeft(Vec2& A, Vec2& B){
    double dx = B.x - A.x;
    double dy = B.y - A.y;
    return (dy < 0) || (dy == 0 && dx > 0);
}

//判断点是否在边内
bool insideEdge(double E, bool topLeft)
{
    if (E < 0)
        return false;

    if (topLeft){
        if(E>=0)
            return true;
        else
            return false;
    }else{
        if (E > 0)
            return true;
    }

    return topLeft;
    //return (E > 0) || (E == 0 && topLeft);
}

Vec4 rasterize::rasterizeGetClipVec(Vec4& vec){
    mat<4,4,double> modelView = TGAmodelView.getModelViewMatrix();
    mat<4,4,double> perspective = TGAperspective.getPerspectiveMatrix();
    return perspective * modelView * vec;
}

void rasterize::rasterizeInit(camera& camera, int width, int height){
    TGAmodelView.lookat(camera, m);

    TGAperspective.setCamera(camera);
    TGAperspective.perspectiveTransform(zBuffer, width, height);
    
    TGAviewPort.setWidth(width);
    TGAviewPort.setHeight(height);
    TGAviewPort.setViewPort();

    // G-Buffer 预渲染使用独立深度缓冲；尺寸不变时保留已有数据，
    // 这样正式着色前的第二次 rasterizeInit 不会清掉 SSAO 结果
    if (gDepth.getWidth() != width || gDepth.getHeight() != height){
        gDepth = Buffer(width, height);
        renderT = renderer(width, height);  // SSAO 与着色器共用的 AO/模糊缓冲区
    }

    // 纯视图矩阵（不含模型矩阵）：G-Buffer 保存的是世界坐标，
    // 恢复与 SSAO 投影都只应使用相机视图，不能混入模型变换
    modelView viewOnly;
    viewOnly.lookat(camera);
    viewMatrix = viewOnly.getModelViewMatrix();

    // 屏幕空间 -> 世界空间的恢复矩阵：每个模型只需算一次，
    // 片元位置由 GBuffer 用它从屏幕坐标和 NDC 深度重建
    gBuffer.resize(width, height);
    mat<4,4,double> worldToScreen = TGAviewPort.getViewPortMatrix() * TGAperspective.getPerspectiveMatrix() * viewMatrix;
    gBuffer.setRecoveryMatrix(worldToScreen.inverse());
}

void rasterize::rasterizeSet(camera& camera, modelView modelView, perspective perspective, clipper clipper, viewPort viewPort, Buffer zBuffer, Model& model, Light& light){
    this->TGAcamera = camera;
    this->TGAmodelView = modelView;
    this->TGAperspective = perspective;
    this->TGAclipper = clipper;
    this->TGAviewPort = viewPort;
    this->zBuffer = zBuffer;
    this->m = model;
    this->light = light;
}

void rasterize::rasterizeSetZbuffer(Buffer zBuffer){
    this->zBuffer = zBuffer;
}

void rasterize::rasterizeSetModel(const Model& model){
    this->m = model;
}

void rasterize::rasterizeSetLight(Light& light){
    this->light = light;
}

void rasterize::rasterizeSetModelView(camera& camera, const Model& model){
    this->TGAmodelView.lookat(camera, model);
}

modelView rasterize::getModelView() const{
    return TGAmodelView;
}

void rasterize::rasterizeSetCamera(camera& camera){
    this->TGAcamera = camera;
}


//单独初始化modelView
void rasterize::initModelView(camera& camera, Model& model){
    TGAmodelView.lookat(camera, model);
}

void rasterize::rasterizeSetShadowShader(ShadowShader& sShader){
    this->sShader = sShader;
}

void rasterize::rasterizeSetPhongShader(phongShader& pShader){
    this->pShader = pShader;
}

void rasterize::rasterizeSetRenderOptions(const RenderOptions& options){
    renderOptions = options;
    // 高光与 SSAO 的开关由 phongShader 内部使用
    pShader.setRenderOptions(options.useSpecular, options.useSSAO);
}



//获取modelView矩阵
mat<4,4,double> rasterize::getModelViewMatrix() const{
    return TGAmodelView.getModelViewMatrix();
}


// 光源视角光栅化一遍模型，只写深度，供主渲染判断阴影
void rasterize::rasterize_shadowMap(const Model& model, bool clear){
    Buffer& shadowMap = sShader.getShadowMap();
    // 多模型共用同一张 shadow map 时，只有第一个模型清空，后面的模型累积深度
    if (clear){
        shadowMap.clear();
    }

    mat<4,4,double> lightSpace = light.getLightSpaceMatrix();
    mat<4,4,double> modelMatrix = model.getModelMatrix();
    int shadowWidth = shadowMap.getWidth();
    int shadowHeight = shadowMap.getHeight();

    for (int i = 0; i < model.nfaces_V(); i++){
        const std::array<int,3> modelFace = model.faceVert(i);
        Vec2 screen[3];
        double ndcZ[3];
        bool behind = false;

        for (int j = 0; j < 3; j++){
            // 模型坐标 -> 世界坐标 -> 光源裁剪空间
            Vec3 world = (modelMatrix * model.vertV(modelFace.at(j)).toVec4()).toVec3();
            Vec4 lightClip = lightSpace * Vec4(world.x, world.y, world.z, 1.0);
            if (lightClip.w <= 0){
                behind = true;
                break;
            }
            // Vec4::xyz() 内部已除以 w，得到 NDC
            Vec3 ndc = lightClip.xyz();
            // NDC -> shadow map 像素坐标，图像 y 向下需要翻转
            screen[j] = Vec2((ndc.x+1)/2.0 * shadowWidth, (1-ndc.y)/2.0 * shadowHeight);
            ndcZ[j] = ndc.z;
        }
        if (behind) continue;

        double triangle_area = signed_triangle_area(screen[0].x, screen[0].y, screen[1].x, screen[1].y, screen[2].x, screen[2].y);
        if (std::fabs(triangle_area) < 1e-6) continue;
        // 统一绕向，保证三角形内部的重心坐标全部为正
        if (triangle_area < 0){
            std::swap(screen[1], screen[2]);
            std::swap(ndcZ[1], ndcZ[2]);
            triangle_area = -triangle_area;
        }

        auto [bbminx,bbmaxx] = std::minmax({screen[0].x, screen[1].x, screen[2].x});
        auto [bbminy,bbmaxy] = std::minmax({screen[0].y, screen[1].y, screen[2].y});
        int minx = std::max(0, static_cast<int>(bbminx));
        int maxx = std::min(shadowWidth - 1, static_cast<int>(bbmaxx));
        int miny = std::max(0, static_cast<int>(bbminy));
        int maxy = std::min(shadowHeight - 1, static_cast<int>(bbmaxy));

        // 每个三角形都开并行区域会反复创建线程池，开销远大于光栅化本身，
        // shadow map 整张图只需写一次深度，这里串行处理已经足够快
        for (int x = minx; x <= maxx; x++){
            for (int y = miny; y <= maxy; y++){
                double alpha = signed_triangle_area(x, y, screen[1].x, screen[1].y, screen[2].x, screen[2].y) / triangle_area;
                double beta  = signed_triangle_area(x, y, screen[2].x, screen[2].y, screen[0].x, screen[0].y) / triangle_area;
                double gamma = signed_triangle_area(x, y, screen[0].x, screen[0].y, screen[1].x, screen[1].y) / triangle_area;
                if (alpha < 0 || beta < 0 || gamma < 0) continue;

                // NDC z 与 1/w 一样在屏幕空间是线性的，直接用屏幕重心插值即可。
                // 若再套一层透视校正，得到的深度会整体偏近，大平面（如地面）会整片自阴影。
                double zNdc = alpha * ndcZ[0] + beta * ndcZ[1] + gamma * ndcZ[2];
                unsigned char z = static_cast < unsigned char >(
                    std:: clamp ((zNdc + 1.0 ) * 0.5 * 254.0 , 0.0 , 254.0 ));
                shadowMap.testAndSet(x, y, z);
            }
        }
    }
}

// G-Buffer 预渲染：与正式着色共用同样的投影、背面剔除和深度测试，
// 但不计算颜色，只把可见片元的位置/法线/深度写进 G-Buffer。
// SSAO 依赖整屏 G-Buffer，因此必须先于正式着色执行（与 shadow map 同理）。
void rasterize::rasterize_gBufferPass(const Model& model, const Material& material, bool clear){
    if (clear){
        gBuffer.clear();
        gDepth.clear();
    }

    const mat<4,4,double> viewPort = TGAviewPort.getViewPortMatrix();
    const mat<4,4,double> modelMatrix = model.getModelMatrix();
    const mat<3,3,double> normalMatrix = model.getNormalMatrix();

    // 深度映射与 rasterize_colorMap 保持一致
    const double N = zBuffer.getNearPlane();
    const double F = zBuffer.getFarPlane();
    const double A = (N + F) / (F - N);
    const double B = -2 * N * F / (F - N);

    for (int i = 0; i < model.nfaces_V(); i++){
        const std::array<int,3> modelFace = model.faceVert(i);
        const std::array<int,3> modelNormalFace = model.faceNormal(i);
        const std::array<int,3> modelTexFace = model.faceTex(i);

        // 先按 Render::draw 的规则把三角形变换到裁剪空间
        std::vector<Vertex> polygon;
        for (int j = 0; j < 3; j++){
            int vIndex = modelFace.at(j);
            Vec3 world = (modelMatrix * model.vertV(vIndex).toVec4()).toVec3();
            Vec3 normal = normalMatrix * model.vertN(modelNormalFace.at(j));
            Vec4 modelPos = model.vertV(vIndex).toVec4();
            Vec4 clipPos = rasterizeGetClipVec(modelPos);
            polygon.push_back(Vertex{clipPos, model.vertN(modelNormalFace.at(j)),
                                     model.vertT(modelTexFace.at(j)), world, normal});
        }

        // 视锥裁剪后重新三角化，避免跨近平面的顶点产生错误投影
        clipper clip;
        clip.isClipped(polygon);
        const std::vector<std::vector<Vertex>> faces = clip.triangulation();

        for (const std::vector<Vertex>& tri : faces){
            if (tri.size() < 3) continue;

            Vec4 p[3];
            Vec3 n[3];
            Vec2 uv[3];
            for (int j = 0; j < 3; j++){
                p[j] = tri[j].position;
                n[j] = tri[j].normalPos;
                uv[j] = tri[j].textureUV;
            }

            Vec2 screen[3];
            double w[3];
            for (int j = 0; j < 3; j++){
                screen[j] = (viewPort * (p[j] / p[j].w)).getScreenCoord();
                w[j] = p[j].w;
            }

            // 背面剔除与绕向统一，规则与 rasterize_colorMap 完全一致
            mat<3,3> ABC = {{{screen[0].x, screen[0].y, 1.}, {screen[1].x, screen[1].y, 1.}, {screen[2].x, screen[2].y, 1.}}};
            if (ABC.determinant() > -1) continue;
            std::swap(screen[1], screen[2]);
            std::swap(w[1], w[2]);
            std::swap(n[1], n[2]);
            std::swap(uv[1], uv[2]);

            double triangle_area = signed_triangle_area(screen[0].x, screen[0].y, screen[1].x, screen[1].y, screen[2].x, screen[2].y);
            if (std::fabs(triangle_area) < 1e-6) continue;

            auto [bbminx,bbmaxx] = std::minmax({screen[0].x, screen[1].x, screen[2].x});
            auto [bbminy,bbmaxy] = std::minmax({screen[0].y, screen[1].y, screen[2].y});
            int minx = std::max(0, static_cast<int>(bbminx));
            int maxx = std::min(gBuffer.getWidth() - 1, static_cast<int>(bbmaxx));
            int miny = std::max(0, static_cast<int>(bbminy));
            int maxy = std::min(gBuffer.getHeight() - 1, static_cast<int>(bbmaxy));

            bool istopleft1 = isTopLeft(screen[0], screen[1]);
            bool istopleft2 = isTopLeft(screen[1], screen[2]);
            bool istopleft3 = isTopLeft(screen[2], screen[0]);

#pragma omp parallel for
            for (int x = minx; x <= maxx; x++){
                for (int y = miny; y <= maxy; y++){
                    double E0 = line_function(x, y, screen[0].x, screen[0].y, screen[1].x, screen[1].y);
                    double E1 = line_function(x, y, screen[1].x, screen[1].y, screen[2].x, screen[2].y);
                    double E2 = line_function(x, y, screen[2].x, screen[2].y, screen[0].x, screen[0].y);
                    if (!(insideEdge(E0, istopleft1) && insideEdge(E1, istopleft2) && insideEdge(E2, istopleft3))) continue;

                    double alpha = signed_triangle_area(x, y, screen[1].x, screen[1].y, screen[2].x, screen[2].y) / triangle_area;
                    double beta  = signed_triangle_area(x, y, screen[2].x, screen[2].y, screen[0].x, screen[0].y) / triangle_area;
                    double gamma = signed_triangle_area(x, y, screen[0].x, screen[0].y, screen[1].x, screen[1].y) / triangle_area;

                    double invW = alpha / w[0] + beta / w[1] + gamma / w[2];
                    double ndcZ = A + B * invW;
                    unsigned char z = static_cast<unsigned char>(
                        std::clamp((ndcZ + 1.0) * 0.5 * 254.0, 0.0, 254.0));
                    // 预渲染使用独立深度缓冲，不能动正式渲染的 zBuffer
                    if (!gDepth.testAndSet(x, y, z)) continue;

                    // 法线与纹理坐标按透视校正插值，保证与着色阶段取到同一个片元
                    Vec3 Np = normalize((alpha * n[0] / w[0] + beta * n[1] / w[1] + gamma * n[2] / w[2]) / invW);
                    Vec2 texUV = (alpha * uv[0] / w[0] + beta * uv[1] / w[1] + gamma * uv[2] / w[2]) / invW;
                    Vec3 fragNormal = material.getNormalMap().calculateNormal(tri, Np, texUV);

                    gBuffer.setPosition(x, y, ndcZ);
                    gBuffer.setNormal(x, y, fragNormal);
                    gBuffer.setDepth(x, y, ndcZ);
                }
            }
        }
    }
}

// SSAO 预渲染：基于完整 G-Buffer 计算环境光遮蔽，模糊后写入内部 renderer。
// 和 shadow map 一样属于提前渲染，必须在正式着色之前跑完，
// 这样 phongShader 在着色时才能读到本帧的模糊 AO。
void rasterize::rasterize_SSAO(){
    const int width = gBuffer.getWidth();
    const int height = gBuffer.getHeight();
    if (width <= 0 || height <= 0) return;

    // 复用 SSAO 类：G-Buffer 与本管线共用，矩阵与 G-Buffer 使用同一套
    SSAO ssao(renderT, gBuffer, width, height);
    ssao.calculateAO(viewMatrix, TGAperspective.getPerspectiveMatrix(), TGAviewPort.getViewPortMatrix());
    ssao.GaussianBlur();
}

renderer& rasterize::getRenderer(){
    return renderT;
}

void rasterize::rasterize_colorMap(const vector<Vertex>& clip, const Material& material, TGAImage& framebuffer){
    // 光源由 pipeline 统一持有，渲染前同步给 shader 供光照/阴影计算使用
    pShader.setLight(light);
    sShader.setLight(light);

    mat<4,4,double> viewPort = TGAviewPort.getViewPortMatrix();
    Vec4 frag_p[clip.size()];
    Vec3 frag_n[clip.size()];
    for (int i = 0; i < clip.size(); i++){
        frag_p[i] = clip[i].position;
        frag_n[i] = clip[i].normalPos;
    }
    
    Vec4 ndc[3] = {frag_p[0]/frag_p[0].w, frag_p[1]/frag_p[1].w, frag_p[2]/frag_p[2].w};
    Vec2 screen[3] = {(viewPort * ndc[0]).getScreenCoord(), (viewPort * ndc[1]).getScreenCoord(), (viewPort * ndc[2]).getScreenCoord()};
    double w[3] = {frag_p[0].w, frag_p[1].w, frag_p[2].w};

    mat<3,3> ABC = {{ {screen[0].x, screen[0].y, 1.}, {screen[1].x, screen[1].y, 1.}, {screen[2].x, screen[2].y, 1.} }};
    // 背面剔除：屏幕 y 轴向下，模型正面在屏幕上呈顺时针，对应 determinant < 0，
    // determinant > 0 的是背面，直接丢弃。
    if (ABC.determinant() > -1) return;

    // 统一绕向：交换 s1、s2 后，正面三角形在屏幕空间变为逆时针（内部点 E > 0），
    // insideEdge 的 E > 0 判断和 top-left 规则才能对正面生效。
    std::swap(screen[1], screen[2]);
    std::swap(w[1], w[2]);
    std:: swap (frag_n[ 1 ], frag_n[ 2 ]);
    // UV 也要跟着换，保证插值权重与顶点属性一一对应
    Vec2 frag_uv[3] = {clip[0].textureUV, clip[1].textureUV, clip[2].textureUV};
    std::swap(frag_uv[1], frag_uv[2]);

    auto [bbminx,bbmaxx] = std::minmax({screen[0].x, screen[1].x, screen[2].x}); // 三角形的包围盒
    auto [bbminy,bbmaxy] = std::minmax({screen[0].y, screen[1].y, screen[2].y}); // 由左上角和右下角定义

    // OpenMP 的循环边界必须是整数，同时把包围盒裁剪到屏幕内
    const int minX = std::max(0, static_cast<int>(std::floor(bbminx)));
    const int maxX = std::min(framebuffer.width() - 1, static_cast<int>(std::ceil(bbmaxx)));
    const int minY = std::max(0, static_cast<int>(std::floor(bbminy)));
    const int maxY = std::min(framebuffer.height() - 1, static_cast<int>(std::ceil(bbmaxy)));
    if (minX > maxX || minY > maxY) {
        return;
    }

    double triangle_area = signed_triangle_area(screen[0].x, screen[0].y, screen[1].x, screen[1].y, screen[2].x, screen[2].y);

    bool istopleft1 = isTopLeft(screen[0], screen[1]);
    bool istopleft2 = isTopLeft(screen[1], screen[2]);
    bool istopleft3 = isTopLeft(screen[2], screen[0]);

#pragma omp parallel for
    for (int x=minX; x<=maxX; x++) {
        for (int y=minY; y<=maxY; y++) {
            double E0 = line_function(x, y, screen[0].x, screen[0].y, screen[1].x, screen[1].y);
            double E1 = line_function(x, y, screen[1].x, screen[1].y, screen[2].x, screen[2].y);
            double E2 = line_function(x, y, screen[2].x, screen[2].y, screen[0].x, screen[0].y);
            bool flag = insideEdge(E0, istopleft1) &&
            insideEdge(E1, istopleft2) &&
            insideEdge(E2, istopleft3);
            if (!flag) continue;

            double alpha = signed_triangle_area(x, y, screen[1].x, screen[1].y, screen[2].x, screen[2].y) / triangle_area;
            double beta = signed_triangle_area(x, y, screen[2].x, screen[2].y, screen[0].x, screen[0].y) / triangle_area;
            double gamma = signed_triangle_area(x, y, screen[0].x, screen[0].y, screen[1].x, screen[1].y) / triangle_area;
            Vec3 bc = {alpha, beta, gamma};
            
            double N = zBuffer.getNearPlane();
            double F = zBuffer.getFarPlane();
            double A = (N+F)/(F-N);
            double B = -2*N*F/(F-N);
            double invW = alpha / w[0] + beta / w[1] + gamma / w[2];
            double ndcZ = A + B * invW;
            unsigned char z = static_cast < unsigned char >(
                std:: clamp ((ndcZ + 1.0 ) * 0.5 * 254.0 , 0.0 , 254.0 ));
            if(!zBuffer.testAndSet(x, y, z)) continue;

            auto [discard, color] = pShader.fragment(bc);
            if (discard) continue;

            // 可见片元的世界坐标由 GBuffer 用恢复矩阵从屏幕坐标 + NDC 深度重建
            gBuffer.setPosition(x, y, ndcZ);
            Vec3 fragWorld = gBuffer.getPosition(x, y);

            // 法线必须按透视校正插值（投影逆矩阵不能用于方向向量）
            Vec3 Np = normalize ((alpha * frag_n[ 0 ] / w[ 0 ]
                                + beta  * frag_n[ 1 ] / w[ 1 ]
                                + gamma * frag_n[ 2 ] / w[ 2 ]) / invW);
            // 纹理坐标也顺便做透视校正（顶点顺序与上面 frag_uv 的交换保持一致）
            Vec2 fragTextureUV = (alpha * frag_uv[0] / w[0]
                                + beta  * frag_uv[1] / w[1]
                                + gamma * frag_uv[2] / w[2]) / invW;

            // 阴影只在开启阴影贴图时查询；关闭时直接视为未遮挡
            bool isShadow = false;
            if (renderOptions.useShadow) {
                Vec4 fragPos = {fragWorld.x, fragWorld.y, fragWorld.z, 1.0};
                Vec4 fragToLight = sShader.fragToLightSpace(fragPos);
                isShadow = sShader.isInShadow(fragToLight);
            }

            // 阶段 5-1 用面法线；其余阶段用顶点法线插值，可选切线空间法线贴图
            Vec3 fragNormal = Np;
            if (renderOptions.flatShading) {
                const Vec3& a = clip[0].worldPos;
                const Vec3& b = clip[1].worldPos;
                const Vec3& c = clip[2].worldPos;
                fragNormal = normalize(crossProduct(b - a, c - a));
                // 面法线与顶点法线方向保持一致，避免绕序导致法线朝内
                if (fragNormal * Np < 0.0) {
                    fragNormal = fragNormal * -1.0;
                }
            } else if (renderOptions.useNormalMap) {
                fragNormal = material.getNormalMap().calculateNormal(clip, Np, fragTextureUV);
            }
            // 记录最终可见片元的几何属性，供后续屏幕空间效果（如 SSAO）使用
            gBuffer.setNormal(x, y, fragNormal);
            gBuffer.setDepth(x, y, ndcZ);

            // 阶段 4 不采样贴图，用基础色；阶段 5 起使用 diffuse 贴图
            TGAColor fragColor;
            if (renderOptions.useDiffuseMap) {
                fragColor = material.getDiffuseMap().sample(fragTextureUV);
            } else {
                auto channel = [](double v) {
                    return static_cast<unsigned char>(std::clamp(v * 255.0, 0.0, 255.0));
                };
                fragColor = TGAColor{
                    channel(renderOptions.baseColor.z),
                    channel(renderOptions.baseColor.y),
                    channel(renderOptions.baseColor.x),
                    255
                };
            }

            // 第 4 个参数是屏幕像素坐标：phongShader 用它查 SSAO 模糊贴图
            Vec3 lightColor = pShader. calculateLight (TGAcamera, fragNormal, fragWorld, Vec2(x, y), isShadow);
            // 逐通道乘光照颜色，并裁剪到 [0,255]（bgra: 0=B, 1=G, 2=R）
            auto toByte = [](double v){ return static_cast<unsigned char>(std::clamp(v, 0.0, 255.0)); };
            TGAColor finalColor = {
                toByte(fragColor.bgra[0] * lightColor.z),
                toByte(fragColor.bgra[1] * lightColor.y),
                toByte(fragColor.bgra[2] * lightColor.x),
                fragColor.bgra[3]
            };
            framebuffer.set(x, y, finalColor);
        }
    }
}

void rasterize::rasterize_updateZBuffer(Buffer& zBuffer){
    this->zBuffer = zBuffer;
}

const Buffer& rasterize::getZBuffer() const {
    return zBuffer;
}

void rasterize::rasterizeClearGBuffer(){
    gBuffer.clear();
}

GBuffer& rasterize::getGBuffer(){
    return gBuffer;
}

void rasterize::rasterize_updatePerspective(){
    TGAperspective.perspectiveTransform(zBuffer, TGAviewPort.getWidth(), TGAviewPort.getHeight());
}
