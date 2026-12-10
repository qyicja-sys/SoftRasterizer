#include "SSAO.h"

SSAO::SSAO(Render& render, GBuffer gBuffer, TangentSpace tangentSpaceBuffer)
    : render(render), gBuffer(gBuffer), tangentSpaceBuffer(tangentSpaceBuffer) {}

//生成采样方向向量
std::vector<Vec3> SSAO::calculateKernelScale(){
    std::vector<Vec3> samples;
    for(int i = 1;i <= sampleCount;i++){
        double r = (double)rand() / RAND_MAX;//随机长度

        //随机方向
        double x = 2.0 * rand() / RAND_MAX - 1.0;
        double y = 2.0 * rand() / RAND_MAX - 1.0;
        double z = (double)rand() / RAND_MAX;
        Vec3 sample = normalize(Vec3(x,y,z)) * r;

        //使采样点集中在片元附件
        double s = lerp(0.1,1.0,pow(i*1.0/sampleCount,2));
        sample = sample * s;
        samples.push_back(sample);
    }

    return samples;
}

void SSAO::calculateAO(Vec2 uv, perspective& projection, viewPort& viewPortMatrix){
    Vec3 position = gBuffer.getPosition(uv.x,uv.y);
    mat<3,3,double> tbn = tangentSpaceBuffer.TBN;
    std::vector<Vec3> samples = calculateKernelScale();
    int count = 0;

    for(int i = 0;i < sampleCount;i++){
        Vec3 pi = position + tbn * samples[i];
        Vec4 clip = projection.getPerspectiveMatrix() * pi.toVec4();
        Vec4 ndc = clip / clip.w;
        Vec2 screen = (viewPortMatrix.getViewPortMatrix() * ndc).getScreenCoord();
        if(pi.z < gBuffer.getDepth(screen.x,screen.y)-bias){
            count++;
        }
    }

    double AO = 1 - count / (double)sampleCount;
    render.setAO(uv, AO);
}
