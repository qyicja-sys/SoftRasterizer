#pragma once
#include <string>
#include <vector>
#include "model/model.h"

// 场景：负责加载并保存一次渲染需要的所有模型
class Scene {
    private:
        // 场景中的全部模型，按加载顺序排列
        std::vector<Model> models;

        // 按 OBJ 路径推导贴图路径，支持两种常见组织方式：
        //   obj/xxx.obj + obj/xxx/xxx_suffix
        //   obj/xxx.obj + obj/xxx_suffix
        // 找不到时返回空字符串
        static std::string findTexture(const std::string& objPath, const std::string& suffix);

    public:
        // 加载一个模型，并自动加载它的 diffuse / 法线贴图
        // position/rotation/scale 为模型的模型变换，默认不缩放、不平移
        void loadModel(const std::string& path,
                       Vec3 position = Vec3(0, 0, 0),
                       Vec3 rotation = Vec3(0, 0, 0),
                       Vec3 scale = Vec3(1, 1, 1));

        // 获取场景中的全部模型（只读引用，避免拷贝整张贴图）
        const std::vector<Model>& getModels() const;
};
