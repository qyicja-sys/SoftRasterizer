#include "phongShader.h"
// 成员函数 vertex 需要 rasterize 的完整定义，头文件里只用前向声明避免循环包含
#include "pipeline/rasterize.h"

phongShader& phongShader::operator=(const phongShader& other) {
    if (this != &other) {
        IShader::operator=(other);      // 先复制基类状态
        shader = other.shader;
        normalMatrix = other.normalMatrix;
        color = other.color;
        render = other.render;
        useSpecular = other.useSpecular;
        useSSAO = other.useSSAO;
    }
    return *this;
}

void phongShader::setRenderOptions(bool specular, bool ssao) {
    useSpecular = specular;
    useSSAO = ssao;
}

void phongShader::setShadow(const IShader* shadow) {
    this->shader = shadow;
}


Vec3 phongShader::calculateLight(camera& camera, Vec3 normalVec, Vec3 fragmentVec, Vec2 screenPos, bool isShadow){
    // isShadow 为 true 表示被遮挡，此时只保留环境光，不能把它当成“加漫反射”的条件
    double shadowFlag = isShadow ? 1:0;
    // 关闭 SSAO 的阶段直接用 1.0，避免读取未计算的 AO 数据
    double SSAO = useSSAO ? render.getBlur(screenPos) : 1.0;

    normalVec = normalMatrix * normalVec;
    normalVec = normalize(normalVec);

    const Material_model& material = model.getMaterial_model();
    const Light& light = getLight();

    // 全部用局部变量，避免并行光栅化时多线程   写同一份 shader 成员（数据竞争）
    Vec3 Ambient = material.Ka.mul(light.getAmbient());

    Vec3 LightVec = normalize(light.getPosition() - fragmentVec);
    double diffuseFactor = std::max(0.0, normalVec*LightVec);
    Vec3 Diffuse = material.Kd.mul(light.getDiffuse()) * diffuseFactor;

    // 只有光照正面（N·L > 0）时反射才有意义，否则跳过镜面项避免背面假高光
    Vec3 Specular(0, 0, 0);
    if (useSpecular && diffuseFactor > 0.0) {
        Vec3 ReflectVec = 2*normalVec*diffuseFactor - LightVec;
        Vec3 ViewVec = normalize(camera.getPosition() - fragmentVec);
        Specular = material.Ks.mul(light.getSpecular())
                 * pow(std::max(0.0, ReflectVec*ViewVec), material.Ns);
    }
    return SSAO*Ambient + (1-shadowFlag)*(Diffuse + Specular);
}

Vec4 phongShader::vertex(const int vert, rasterize& TGArasterize) const {
    Vec3 v = model.vertV(vert);
    Vec4 v4 = v.toVec4();
    return TGArasterize.rasterizeGetClipVec(v4);
        //return v4;
}

std::pair<bool,TGAColor> phongShader::fragment(const Vec3 bar) const {
    return {false, color};                                    // 暂时处理
}