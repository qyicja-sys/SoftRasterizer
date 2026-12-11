#pragma once
#include "geometry/vec/Vec.h"
#include "camera/camera.h"
#include "geometry/matrix/matrix.h"
#include "model/model.h"
#include "buffer/buffer.h"
#include "light/light.h"

class IShader {
private:
    const Model &model;
    mat<4, 4, double> recoveryMatrix;
    Light light;

public:
    //共用方法
    //构造函数
    IShader(const Model &model) : model(model) {}
    // 类内含 const Model& 引用成员，编译器会删除隐式拷贝赋值运算符。
    // 显式实现：复制其余可赋值状态，model 引用保持构造时的绑定不变。
    IShader& operator=(const IShader& other) {
        if (this != &other) {
            recoveryMatrix = other.recoveryMatrix;
            light = other.light;
        }
        return *this;
    }
    // 初始化光源空间矩阵
    void setLightMatrix(
        const mat<4, 4, double>& view,
        const mat<4, 4, double>& projection
    );
    // 设置恢复矩阵
    void setRecoveryMatrix(const mat<4, 4, double>& recoveryMatrix);
    // 获取恢复矩阵
    mat<4, 4, double> getRecoveryMatrix() const;
    // 设置光源
    void setLight(const Light& light);
    // 获取光源
    Light& getLight();
    // const 版本：供 const 成员函数（如 fragToLightSpace）只读访问
    const Light& getLight() const;

    virtual std::pair<bool,TGAColor> fragment(const Vec3 bar) const = 0;


    //shadowShader方法
    // 获取 Shadow Map
    

    

    // 光照计算：默认返回白光（不改变片元颜色），需要光照的派生类覆盖它
    virtual Vec3 calculateLight(camera& cam, Vec3 normalVec, Vec3 fragmentVec, Vec2 uv, bool isShadow) {
        (void)cam;
        (void)normalVec;
        (void)fragmentVec;
        (void)uv;
        (void)isShadow;
        return Vec3(1, 1, 1);
    }
};