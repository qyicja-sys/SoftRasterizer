#include "scene/scene.h"
#include <fstream>
#include <iostream>
#include <utility>

std::string Scene::findTexture(const std::string& objPath, const std::string& suffix) {
    // 拆分目录与文件名：obj/african_head.obj -> 目录 "obj/"，文件名 "african_head"
    size_t slash = objPath.find_last_of("/\\");
    size_t nameStart = (slash == std::string::npos) ? 0 : slash + 1;
    std::string dir = objPath.substr(0, nameStart);

    size_t dot = objPath.find_last_of('.');
    size_t nameEnd = (dot == std::string::npos || dot < nameStart) ? objPath.size() : dot;
    std::string stem = objPath.substr(nameStart, nameEnd - nameStart);

    // 依次尝试“同名子目录”和“同目录”两种贴图位置
    std::vector<std::string> candidates = {
        dir + stem + "/" + stem + suffix,
        dir + stem + suffix
    };
    for (const std::string& path : candidates) {
        std::ifstream file(path);
        if (file.is_open()) {
            return path;
        }
    }
    return "";
}

void Scene::loadModel(const std::string& path, Vec3 position, Vec3 rotation, Vec3 scale) {
    Model model;
    if (!model.load(path)) {
        std::cerr << "模型加载失败: " << path << std::endl;
        return;
    }

    // 使用调用方传入的变换，不再写死
    model.setModelMatrix(position, rotation, scale);
    model.setNormalMatrix();

    // 按 OBJ 路径寻找同名贴图；缺失时保留空贴图，由 Texture 采样返回白色
    Material material;

    std::string diffusePath = findTexture(path, "_diffuse.tga");
    if (!diffusePath.empty()) {
        Texture diffuseTexture;
        if (diffuseTexture.load(diffusePath)) {
            material.setDiffuseMap(diffuseTexture);
        }
    }

    // Texture::calculateNormal 按切线空间（TBN）处理法线贴图，
    // 因此优先使用切线空间版本；物体空间版本只在没有切线版本时回退
    std::string normalPath = findTexture(path, "_nm_tangent.tga");
    if (normalPath.empty()) {
        normalPath = findTexture(path, "_nm.tga");
    }
    if (!normalPath.empty()) {
        Texture normalTexture;
        if (normalTexture.load(normalPath)) {
            material.setNormalMap(normalTexture);
        }
    }

    // 材质光照参数与原主程序保持一致
    model.setMaterial(Vec3(0.4, 0.4, 0.4), Vec3(0.8, 0.8, 0.8), Vec3(0.5, 0.5, 0.5), 32.0, material);

    models.push_back(std::move(model));
}

const std::vector<Model>& Scene::getModels() const {
    return models;
}
