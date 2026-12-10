#pragma once
#include <vector>
#include "geometry/vec/Vec.h"
#include "geometry/matrix/matrix.h"

// G-Buffer：按屏幕坐标保存最终可见片元的几何属性。
// 每个屏幕像素对应一个槽位，只记录通过深度测试的那个片元的
// 位置、法线与深度，用来描述屏幕上最终可见的点。
class GBuffer {
private:
    int width = 0;
    int height = 0;
    std::vector<Vec3> positionBuffer;   // 片元位置（世界空间）
    std::vector<Vec3> normalBuffer;     // 片元法线（世界空间，已归一化）
    std::vector<double> depthBuffer;    // 片元深度
    mat<4,4,double> recoveryMatrix;     // 屏幕空间 -> 世界空间的恢复矩阵（逆矩阵）

public:
    GBuffer() = default;
    GBuffer(int width, int height);

    void resize(int width, int height);
    void clear();

    int getWidth() const;
    int getHeight() const;

    // 保存屏幕空间 -> 世界空间的恢复矩阵，供位置重建使用
    void setRecoveryMatrix(const mat<4,4,double>& matrix);
    // 传入屏幕像素坐标与 NDC 深度，内部乘恢复矩阵还原世界位置
    void setPosition(int x, int y, double ndcZ);
    void setNormal(int x, int y, const Vec3& normal);
    void setDepth(int x, int y, double depth);

    Vec3 getPosition(int x, int y) const;
    Vec3 getNormal(int x, int y) const;
    double getDepth(int x, int y) const;
};
