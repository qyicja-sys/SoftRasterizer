#pragma once
#include "geometry/vec/Vec.h"

// 分阶段渲染开关：默认全部开启，保持原有完整渲染行为。
// 阶段 4/5 通过关闭贴图、法线贴图、阴影、SSAO，得到递进的演示效果。
struct RenderOptions {
    bool useDiffuseMap = true;   // 是否采样 diffuse 贴图
    bool useNormalMap = true;    // 是否采样切线空间法线贴图
    bool useSpecular = true;     // 是否计算高光项
    bool useShadow = true;       // 是否查询阴影贴图
    bool useSSAO = true;         // 是否读取 SSAO
    bool flatShading = false;    // true 时用面法线（阶段 5-1），false 时用顶点法线插值
    Vec3 baseColor{0.8, 0.8, 0.8}; // 不采样 diffuse 贴图时的基础色
    Vec3 lightPosition{0.2, 2.0, 3.5}; // 场景主光源位置；阶段 5 用侧光突出材质与阴影
};
