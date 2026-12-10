#pragma once
#include "texture/Texture.h"
#include "geometry/vec/Vec.h"

class Material{
    private:
        Vec3 baseColor;//基础颜色
        Texture specularMap;//高光贴图
        Texture diffuseMap;//漫反射贴图
        Texture normalMap;//法线贴图
        Texture roughNessMap;//粗糙度贴图
        Texture metallicMap;//金属度贴图
        Texture AoMap;//环境光遮挡贴图
        Texture emissionMap;//发光贴图
        Texture heightMap;//高度贴图
    public:
        Material() = default;
        ~Material() = default;

        void setBaseColor(Vec3 baseColor);
        void setSpecularMap(Texture specularMap);
        void setDiffuseMap(Texture diffuseMap);
        void setNormalMap(Texture normalMap);
        void setRoughNessMap(Texture roughNessMap);
        void setMetallicMap(Texture metallicMap);
        void setAoMap(Texture AoMap);
        void setEmissionMap(Texture emissionMap);
        void setHeightMap(Texture heightMap);

        Vec3 getBaseColor() const;
        // 贴图返回引用：Texture 内含整张图像数据，按值返回会在热路径产生巨量拷贝
        const Texture& getSpecularMap() const;
        const Texture& getDiffuseMap() const;
        const Texture& getNormalMap() const;
        const Texture& getRoughNessMap() const;
        const Texture& getMetallicMap() const;
        const Texture& getAoMap() const;
        const Texture& getEmissionMap() const;
        const Texture& getHeightMap() const;
};
