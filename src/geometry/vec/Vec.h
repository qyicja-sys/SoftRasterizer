#pragma once
#include <cmath>
#include <cassert>
#include <iostream>
#include <vector>
#include "geometry/matrix/matrix.h"

// 严格 -std=c++17 下 <cmath> 不暴露 M_PI，这里兜底定义；已有定义时不重复定义
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

struct Vec2{
    double x;
    double y;

    Vec2() : x(0), y(0) {}
    Vec2(double x,double y) : x(x), y(y) {}

    // 下标访问：供通用「矩阵 × 向量」按分量读写
    double& operator[](std::size_t i)       { return i == 0 ? x : y; }
    double  operator[](std::size_t i) const { return i == 0 ? x : y; }

    // 向量的加减法
    Vec2 operator+(const Vec2& other) const {
        return Vec2(x + other.x, y + other.y);
    }
    Vec2 operator-(const Vec2& other) const {
        return Vec2(x - other.x, y - other.y);
    }
    // 向量的点积
       double operator*(const Vec2& other) const {
        return x * other.x + y * other.y;
    }
    //向量的乘法
    Vec2 operator*(const double& other) const {
        return Vec2(x * other, y * other);
    }
    //向量的除法
    Vec2 operator/(const double& other) const {
        return Vec2(x / other, y / other);
    }

    // 向量的模长
    double magnitude() const {
        return std::sqrt(x * x + y * y);
    }
};

// 常量乘向量：支持 "常量 * Vec2"
inline Vec2 operator*(double s, const Vec2& v) {
    return v * s;
}

// 前置声明：Vec3::toVec4() 返回 Vec4，定义放在 Vec4 之后
struct Vec4;

// 模型空间中的三维点：x、y、z 对应 OBJ 文件 v 行的三个数。
// 本轮只做线框，z 暂时不参与绘制，但先原样保留，后面做深度测试要用。
struct Vec3{
    double x;
    double y;
    double z;

    Vec3() : x(0), y(0), z(0) {}
    Vec3(double x,double y, double z) : x(x), y(y), z(z) {}

    // 下标访问：供通用「矩阵 × 向量」按分量读写
    double& operator[](std::size_t i)       { return i == 0 ? x : (i == 1 ? y : z); }
    double  operator[](std::size_t i) const { return i == 0 ? x : (i == 1 ? y : z); }

    // 向量的加减法
    Vec3 operator+(const Vec3& other) const {
        return Vec3(x + other.x, y + other.y, z + other.z);
    }
    Vec3 operator-(const Vec3& other) const {
        return Vec3(x - other.x, y - other.y, z - other.z);
    }
    // 向量的点积
       double operator*(const Vec3& other) const {
        return x * other.x + y * other.y + z * other.z;
    }

    //向量的乘法
    Vec3 operator*(const double& other) const {
        return Vec3(x * other, y * other, z * other);
    }

    //向量的除法
    Vec3 operator/(const double& other) const {
        return Vec3(x / other, y / other, z / other);
    }

    //逐分量相乘（各通道分别相乘，用于颜色/光照强度）
    Vec3 mul(const Vec3& other) const {
        return Vec3(x * other.x, y * other.y, z * other.z);
    }

    // 向量的模长
    double magnitude() const {
        return std::sqrt(x * x + y * y + z * z);
    }

    //vec3转vec4（定义见文件末尾，Vec4 定义之后）
    Vec4 toVec4() const;
};

// 向量维度 traits：检查「矩阵 × 向量」时向量维度是否等于矩阵列数
template <typename V> struct vec_dim;
template <> struct vec_dim<Vec2> { static constexpr std::size_t value = 2; };
template <> struct vec_dim<Vec3> { static constexpr std::size_t value = 3; };
template <> struct vec_dim<Vec4> { static constexpr std::size_t value = 4; };  // Vec4 前置声明已足够

// 按维度选择向量类型：矩阵 R 行对应结果向量维度 R
template <std::size_t N> struct vec_of;
template <> struct vec_of<2> { using type = Vec2; };
template <> struct vec_of<3> { using type = Vec3; };
template <> struct vec_of<4> { using type = Vec4; };

// 通用「矩阵 × 列向量」：mat<R,C> × 维度为 C 的向量，得到维度为 R 的向量
// 覆盖 3x3/4x4 方阵以及 mat<4,3> × Vec3 这类非方阵情形
template <std::size_t R, std::size_t C, typename T, typename V>
typename vec_of<R>::type operator*(const mat<R, C, T>& m, const V& v) {
    static_assert(vec_dim<V>::value == C, "向量维度必须等于矩阵的列数");

    typename vec_of<R>::type result{};
    for (std::size_t r = 0; r < R; ++r) {
        double sum = 0.0;
        for (std::size_t c = 0; c < C; ++c) {
            sum += m(r, c) * v[c];
        }
        result[r] = sum;
    }
    return result;
}

// 常量乘向量：成员 operator* 只支持 "向量 * 常量"，常量写在左侧需要这个自由函数
inline Vec3 operator*(double s, const Vec3& v) {
    return v * s;
}

// 绕坐标轴旋转，angle 单位为度。这些函数不依赖 this，做成自由函数便于在 main 里直接调用
inline Vec3 rotX(const Vec3& v, double angle) {
    double a = angle*M_PI/180.0;
    mat<3,3> Rx{{1,0,0}, {0,std::cos(a),-std::sin(a)}, {0,std::sin(a),std::cos(a)}};
    return Rx*v;
}

inline Vec3 rotY(const Vec3& v, double angle) {
    double a = angle*M_PI/180.0;
    mat<3,3> Ry{{{std::cos(a), 0, std::sin(a)}, {0,1,0}, {-std::sin(a), 0, std::cos(a)}}};
    return Ry*v;
}

inline Vec3 rotZ(const Vec3& v, double angle) {
    double a = angle*M_PI/180.0;
    mat<3,3> Rz{{{std::cos(a),-std::sin(a),0}, {std::sin(a),std::cos(a),0}, {0,0,1}}};
    return Rz*v;
}

inline Vec3 crossProduct(const Vec3& a, const Vec3& b){
    return Vec3(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x);
}

inline Vec3 normalize(const Vec3& v){
    return v / v.magnitude();
}

struct Vec4{
    double x;
    double y;
    double z;
    double w;

    //默认构造函数
    Vec4() : x(0), y(0), z(0), w(0) {}

    Vec4(double x,double y, double z, double w) : x(x), y(y), z(z), w(w) {}

    // 下标访问：供通用「矩阵 × 向量」按分量读写
    double& operator[](std::size_t i)       { return i == 0 ? x : (i == 1 ? y : (i == 2 ? z : w)); }
    double  operator[](std::size_t i) const { return i == 0 ? x : (i == 1 ? y : (i == 2 ? z : w)); }

    // 向量的加减法
    Vec4 operator+(const Vec4& other) const {
        return Vec4(x + other.x, y + other.y, z + other.z, w + other.w);
    }

    //向量加常量
    Vec4 operator+(const float& other) const {
        return Vec4(x + other, y + other, z + other, w + other);
    }

    Vec4 operator-(const Vec4& other) const {
        return Vec4(x - other.x, y - other.y, z - other.z, w - other.w);
    }

    //向量减常量
    Vec4 operator-(const float& other) const {
        return Vec4(x - other, y - other, z - other, w - other);
    }

    // 向量的点积
       double operator*(const Vec4& other) const {
        return x * other.x + y * other.y + z * other.z + w * other.w;
    }

    // 向量乘以常量
    Vec4 operator*(const float& other) const {
        return Vec4(x * other, y * other, z * other, w * other);
    }

    // 向量的除法
    Vec4 operator/(const float& other) const {
        return Vec4(x / other, y / other, z / other, w / other);
    }

    //向量的除法
    Vec4 operator/(const Vec4& other) const {
        return Vec4(x / other.x, y / other.y, z / other.z, w / other.w);
    }

    // 向量的模长
    double magnitude() const {
        return std::sqrt(x * x + y * y + z * z + w * w);
    }

    Vec2 getScreenCoord() const{
        return Vec2(x, y);
    }

    //齐次坐标透视除法：xyz 各分量除以 w，得到 Vec3
    Vec3 xyz() const {
        return Vec3(x / w, y / w, z / w);
    }

    //vec4转vec3（定义见文件末尾）
    Vec3 toVec3() const;
};

//vec4 转 vec3：齐次坐标 w 去掉
inline Vec3 Vec4::toVec3() const {
    return Vec3(x, y, z);
}

//vec3 转 vec4：齐次坐标 w 补 1
inline Vec4 Vec3::toVec4() const {
    return Vec4(x, y, z, 1);
}

// mat 按列取向量：m[num] 返回第 num 列
// 定义必须放在 Vec3/Vec4 之后，因为返回类型需要完整定义
template <std::size_t R, std::size_t C, typename T>
typename mat<R, C, T>::column_type mat<R, C, T>::operator[](std::size_t num) const {
    if constexpr (R == 2) {
        return Vec2((*this)(0, num), (*this)(1, num));
    } else if constexpr (R == 3) {
        return Vec3((*this)(0, num), (*this)(1, num), (*this)(2, num));
    } else {
        static_assert(R == 4, "operator[] 仅支持 2 行、3 行或 4 行矩阵");
        return Vec4((*this)(0, num), (*this)(1, num), (*this)(2, num), (*this)(3, num));
    }
}