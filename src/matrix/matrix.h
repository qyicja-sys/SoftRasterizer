#pragma once
#include <cmath>
#include <cstddef>
#include <initializer_list>
#include <type_traits>
#include <utility>

// 前置声明：按列取向量的返回类型定义在 Vec.h
// （Vec.h 包含本文件，因此这里不能反向包含，只能前向声明）
struct Vec2;
struct Vec3;
struct Vec4;

// 行列数用 std::size_t 更贴合数组下标，避免 int -> size_t 的隐式转换告警
template <std::size_t R, std::size_t C, typename T = double>
struct mat{
    T data[R][C];

    // 列向量类型：2 行矩阵取列得到 Vec2，3 行矩阵取列得到 Vec3，4 行矩阵取列得到 Vec4
    using column_type = std::conditional_t<(R == 2), Vec2,
                         std::conditional_t<(R == 3), Vec3, Vec4>>;

    // 行列访问
    T&       operator()(std::size_t r, std::size_t c)       { return data[r][c]; }
    const T& operator()(std::size_t r, std::size_t c) const { return data[r][c]; }

    // 按列取向量：m[num] 返回第 num 列
    // 定义放在 Vec.h 末尾，因为返回类型需要 Vec3 / Vec4 的完整定义
    column_type operator[](std::size_t num) const;

    // 默认构造：全部元素置零，方便先声明后赋值
    mat() : data{} {}

    //构造函数
    mat(std::initializer_list<std::initializer_list<T>> values) {
        std::size_t r = 0;

        for (const auto& row : values) {
            std::size_t c = 0;

            for (const auto& value : row) {
                data[r][c++] = value;
            }

            ++r;
        }
    }

    // 用列向量构造矩阵：列向量个数须等于列数 C，2 行矩阵用 Vec2，3 行矩阵用 Vec3，4 行矩阵用 Vec4
    // 例：mat<2,2> U = {dUV1, dUV2};  // dUV1、dUV2 分别为第 0、1 列
    template <typename... Cols>
    mat(const Cols&... cols) : data{} {
        static_assert(sizeof...(Cols) == C, "列向量个数必须等于矩阵的列数");
        static_assert((std::is_same_v<Cols, column_type> && ...),
                      "列向量类型必须与矩阵行数匹配（2 行用 Vec2，3 行用 Vec3，4 行用 Vec4）");

        column_type columns[C] = {cols...};
        for (std::size_t c = 0; c < C; ++c) {
            if constexpr (R == 2) {
                data[0][c] = static_cast<T>(columns[c].x);
                data[1][c] = static_cast<T>(columns[c].y);
            } else if constexpr (R == 3) {
                data[0][c] = static_cast<T>(columns[c].x);
                data[1][c] = static_cast<T>(columns[c].y);
                data[2][c] = static_cast<T>(columns[c].z);
            } else {
                static_assert(R == 4, "列向量构造仅支持 2 行、3 行或 4 行矩阵");
                data[0][c] = static_cast<T>(columns[c].x);
                data[1][c] = static_cast<T>(columns[c].y);
                data[2][c] = static_cast<T>(columns[c].z);
                data[3][c] = static_cast<T>(columns[c].w);
            }
        }
    }

    // 方阵行列式：高斯消元 + 部分主元选择
    T determinant() const {
        static_assert(R == C, "determinant() 仅支持方阵");

        T a[R][C];
        for (std::size_t r = 0; r < R; ++r) {
            for (std::size_t c = 0; c < C; ++c) {
                a[r][c] = data[r][c];
            }
        }

        T det = T(1);
        for (std::size_t col = 0; col < R; ++col) {
            // 在当前列中选取绝对值最大的元素作为主元，提高数值稳定性
            std::size_t pivot = col;
            for (std::size_t r = col + 1; r < R; ++r) {
                if (std::abs(a[r][col]) > std::abs(a[pivot][col])) {
                    pivot = r;
                }
            }

            // 主元为 0 说明矩阵奇异，行列式为 0
            if (a[pivot][col] == T(0)) {
                return T(0);
            }

            // 行交换会使行列式符号取反
            if (pivot != col) {
                for (std::size_t c = 0; c < C; ++c) {
                    std::swap(a[col][c], a[pivot][c]);
                }
                det = -det;
            }

            det *= a[col][col];

            // 消去当前列下方的元素
            for (std::size_t r = col + 1; r < R; ++r) {
                const T factor = a[r][col] / a[col][col];
                for (std::size_t c = col; c < C; ++c) {
                    a[r][c] -= factor * a[col][c];
                }
            }
        }
        return det;
    }

    // 方阵求逆：高斯-约当消元 + 部分主元选择
    // 奇异矩阵（不可逆）返回全零矩阵
    mat<R, C, T> inverse() const {
        static_assert(R == C, "inverse() 仅支持方阵");

        // 增广矩阵 [A | I]，对 A 消元的同时对 I 做相同行变换，最终 I 变为 A 的逆
        T a[R][C];
        T inv[R][C] = {};
        for (std::size_t r = 0; r < R; ++r) {
            for (std::size_t c = 0; c < C; ++c) {
                a[r][c] = data[r][c];
            }
            inv[r][r] = T(1);
        }

        for (std::size_t col = 0; col < R; ++col) {
            // 在当前列中选取绝对值最大的元素作为主元，提高数值稳定性
            std::size_t pivot = col;
            for (std::size_t r = col + 1; r < R; ++r) {
                if (std::abs(a[r][col]) > std::abs(a[pivot][col])) {
                    pivot = r;
                }
            }

            // 主元为 0 说明矩阵奇异，无法求逆
            if (a[pivot][col] == T(0)) {
                return mat<R, C, T>{};
            }

            // 行交换：A 和 I 必须同步交换
            if (pivot != col) {
                for (std::size_t c = 0; c < C; ++c) {
                    std::swap(a[col][c], a[pivot][c]);
                    std::swap(inv[col][c], inv[pivot][c]);
                }
            }

            // 主元归一化，使主元变为 1
            const T invPivot = T(1) / a[col][col];
            for (std::size_t c = 0; c < C; ++c) {
                a[col][c] *= invPivot;
                inv[col][c] *= invPivot;
            }

            // 消去其他行的当前列元素，把 A 化为单位阵
            for (std::size_t r = 0; r < R; ++r) {
                if (r == col) {
                    continue;
                }
                const T factor = a[r][col];
                if (factor == T(0)) {
                    continue;
                }
                for (std::size_t c = 0; c < C; ++c) {
                    a[r][c] -= factor * a[col][c];
                    inv[r][c] -= factor * inv[col][c];
                }
            }
        }

        mat<R, C, T> result;
        for (std::size_t r = 0; r < R; ++r) {
            for (std::size_t c = 0; c < C; ++c) {
                result(r, c) = inv[r][c];
            }
        }
        return result;
    }
};

// 矩阵乘法运算符：R x K 乘 K x C，得到 R x C
// 要求左矩阵的列数 K 与右矩阵的行数 K 一致，否则模板参数推导失败
template <std::size_t R, std::size_t K, std::size_t C, typename T>
mat<R, C, T> operator*(const mat<R, K, T>& lhs, const mat<K, C, T>& rhs) {
    mat<R, C, T> result;
    for (std::size_t r = 0; r < R; ++r) {
        for (std::size_t c = 0; c < C; ++c) {
            for (std::size_t k = 0; k < K; ++k) {
                result(r, c) += lhs(r, k) * rhs(k, c);
            }
        }
    }
    return result;
}

class matrix{
    private:
        mat<3, 3> m;
        
    public:
        matrix(mat<3, 3> m) : m(m) {}

        // 矩阵乘法
        mat<3, 3, float> matrix_33(const mat<3, 3, float>& lhs, const mat<3, 3, float>& rhs1);
        mat<4, 4, float> matrix_44(const mat<4, 4, float>& lhs, const mat<4, 4, float>& rhs1);

        float determinant();

        // 平移矩阵 T：沿 x/y/z 平移 (tx, ty, tz)
        static mat<4, 4, double> translate(double tx, double ty, double tz);

        // 绕 x / y / z 轴的旋转矩阵，angle 为角度制
        static mat<4, 4, double> rotationX(double angle);
        static mat<4, 4, double> rotationY(double angle);
        static mat<4, 4, double> rotationZ(double angle);

        // 缩放矩阵 S：沿 x/y/z 缩放 (sx, sy, sz)
        static mat<4, 4, double> scale(double sx, double sy, double sz);
};
