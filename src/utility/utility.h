#pragma once

// 通用线性插值：t = 0 时返回 a，t = 1 时返回 b
// 除标量外，凡是支持 +、- 以及「乘以标量」的类型（如 Vec2/Vec3/Vec4）都可以使用
template <typename T, typename U>
T lerp(const T& a, const T& b, U t) {
    return a + (b - a) * t;
}
