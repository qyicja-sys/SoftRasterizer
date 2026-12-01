#include "phongShader.h"


Vec3 phongShader::calculateLight(camera& camera, Vec3 normalVec, Vec3 fragmentVec){
    normalVec = normalMatrix * normalVec;
    normalVec = normalize(normalVec);

    Material_model material = model.getMaterial();
    Light light = model.getLight();

    // 全部用局部变量，避免并行光栅化时多线程   写同一份 shader 成员（数据竞争）
    Vec3 Ambient = material.Ka.mul(light.ambient);

    Vec3 LightVec = normalize(light.position - fragmentVec);
    double diffuseFactor = std::max(0.0, normalVec*LightVec);
    Vec3 Diffuse = material.Kd.mul(light.diffuse) * diffuseFactor;

    // 只有光照正面（N·L > 0）时反射才有意义，否则跳过镜面项避免背面假高光
    Vec3 Specular(0, 0, 0);
    if (diffuseFactor > 0.0) {
        Vec3 ReflectVec = 2*normalVec*diffuseFactor - LightVec;
        Vec3 ViewVec = normalize(camera.getPosition() - fragmentVec);
        Specular = material.Ks.mul(light.specular)
                 * pow(std::max(0.0, ReflectVec*ViewVec), material.Ns);
    }
    return Ambient + Diffuse + Specular;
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