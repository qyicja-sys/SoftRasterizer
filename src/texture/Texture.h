#pragma once
#include <algorithm>
#include <vector>
#include "geometry/vec/Vec.h"
#include "TGAImage.h"

struct Vertex;

enum class WrapMode {
    Clamp,
    Repeat,
    Mirror
};

class Texture {
private:
    TGAImage image;
    int width = 0;
    int height = 0;

    WrapMode wrapMode = WrapMode::Clamp;

public:
    // 加载纹理
    bool load(const std::string& filename);

    // 获取纹理颜色（最近邻采样）
    TGAColor sample(const Vec2& uv) const;

    // fragNormal 为片元世界空间法线，fragUV 为透视校正后的纹理坐标（用于采样法线贴图）
    Vec3 calculateNormal(const std::vector<Vertex>& clip, const Vec3& fragNormal, const Vec2& fragUV) const;

    int getWidth() const;
    int getHeight() const;
};