#include "material.h"

Material::Material()
{
}
Material::~Material()
{
}

void Material::setBaseColor(Vec3 baseColor)
{
    this->baseColor = baseColor;
}
Vec3 Material::getBaseColor() const
{
    return baseColor;
}
void Material::setSpecularMap(Texture specularMap)
{
    this->specularMap = specularMap;
}
Texture Material::getSpecularMap() const
{
    return specularMap;
}
void Material::setDiffuseMap(Texture diffuseMap)
{
    this->diffuseMap = diffuseMap;
}
Texture Material::getDiffuseMap() const
{
    return diffuseMap;
}
void Material::setNormalMap(Texture normalMap)
{
    this->normalMap = normalMap;
}
Texture Material::getNormalMap() const
{
    return normalMap;
}
void Material::setRoughNessMap(Texture roughNessMap)
{
    this->roughNessMap = roughNessMap;
}
Texture Material::getRoughNessMap() const
{
    return roughNessMap;
}
void Material::setMetallicMap(Texture metallicMap)
{
    this->metallicMap = metallicMap;
}
Texture Material::getMetallicMap() const
{
    return metallicMap;
}
void Material::setAoMap(Texture AoMap)
{
    this->AoMap = AoMap;
}
Texture Material::getAoMap() const
{
    return AoMap;
}
void Material::setEmissionMap(Texture emissionMap)
{
    this->emissionMap = emissionMap;
}
Texture Material::getEmissionMap() const
{
    return emissionMap;
}
void Material::setHeightMap(Texture heightMap)
{
    this->heightMap = heightMap;
}
Texture Material::getHeightMap() const
{
    return heightMap;
}
