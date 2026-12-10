#pragma once
#include "geometry/vec/Vec.h"
#include <vector>

class renderTarget{
    private:
        int width, height;
        std::vector<double> data;
    public:
        renderTarget(int width,int height);
        ~renderTarget();

        void set(Vec2 uv,double value);
        const double& get(Vec2 uv) const;

        void clear();
};