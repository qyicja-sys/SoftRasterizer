#pragma once

#include "geometry/matrix/matrix.h"
#include "geometry/vec/Vec.h"

// 三角形的切线空间基：T 切线、B 副切线、N 法线，TBN 为三者按列组成的矩阵
struct TangentSpace {
    Vec3 T;
    Vec3 B;
    Vec3 N;
    mat<3, 3, double> TBN;

    // UV 退化（行列式为 0，解不出切线）时为 false，此时 TBN 保持单位基
    bool valid = true;

    // 默认构造：单位基
    TangentSpace()
        : T(1.0, 0.0, 0.0), B(0.0, 1.0, 0.0), N(0.0, 0.0, 1.0), TBN{T, B, N} {}

    // 由三角形三个世界坐标顶点、对应纹理坐标和片元法线构造正交化的切线空间
    TangentSpace(const Vec3& v0, const Vec3& v1, const Vec3& v2,
                 const Vec2& uv0, const Vec2& uv1, const Vec2& uv2,
                 const Vec3& fragNormal);
};

inline TangentSpace::TangentSpace(const Vec3& v0, const Vec3& v1, const Vec3& v2,
                                  const Vec2& uv0, const Vec2& uv1, const Vec2& uv2,
                                  const Vec3& fragNormal)
    : T(1.0, 0.0, 0.0), B(0.0, 1.0, 0.0), N(fragNormal), TBN{T, B, N} {
    Vec3 E1 = v1 - v0;
    Vec3 E2 = v2 - v0;

    Vec2 deltaUV1 = uv1 - uv0;
    Vec2 deltaUV2 = uv2 - uv0;

    mat<3, 2, double> E = {E1, E2};
    mat<2, 2, double> U = {deltaUV1, deltaUV2};
    if (U.determinant() == 0.0) {
        valid = false;
        return;
    }

    // 切线与副切线由顶点差与 UV 差的线性关系解出
    mat<3, 2, double> tb = E * U.inverse();
    T = tb[0];
    B = tb[1];

    // 以片元法线为基准做 Gram-Schmidt 正交化，保证 T、B、N 构成正交基
    T = normalize(T - fragNormal * (fragNormal * T));
    B = normalize(B - fragNormal * (fragNormal * B) - T * (T * B));

    TBN = mat<3, 3, double>{T, B, N};
}
