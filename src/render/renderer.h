#pragma once
#include "texture/RenderTarget.h"
#include "geometry/vec/Vec.h"


class renderer {
public:
    private:
        int width;
        int height;
        renderTarget aoTexture;
        renderTarget blurTexture;

    public:
        // 尺寸由 rasterizeInit 按视口重建
        renderer(int width = 0, int height = 0) : width(width), height(height), aoTexture(width, height), blurTexture(width, height) {}
        ~renderer() = default;

        void setAO(Vec2 uv,double AO);
        const double& getAO(Vec2 uv) const;

        int getWidth() const { return width; }
        int getHeight() const { return height; }

        void setBlur(Vec2 uv,double blur);
        const double& getBlur(Vec2 uv) const;
};