#pragma once
#include <string>
#include "geometry/vec/Vec.h"
#include "geometry/matrix/matrix.h"
#include "pipeline/modelView.h"
#include "camera/camera.h"

struct spotLight{
    double fov;
    double aspect;
    double nearPlane;
    double farPlane;
};

class Light {
public:
    Light() = default;
    void setLight(Vec3 position, Vec3 ambient, Vec3 diffuse, Vec3 specular){
        this->position = position;
        this->ambient = ambient;
        this->diffuse = diffuse;
        this->specular = specular;
    }

    // ---- 光源类型 ----
    const std::string& getType() const { return type; }
    void setType(const std::string& type);

    // ---- 光照参数 ----
    Vec3 getAmbient() const { return ambient; }
    void setAmbient(const Vec3& ambient) { this->ambient = ambient; }

    Vec3 getDiffuse() const { return diffuse; }
    void setDiffuse(const Vec3& diffuse) { this->diffuse = diffuse; }

    Vec3 getSpecular() const { return specular; }
    void setSpecular(const Vec3& specular) { this->specular = specular; }

    double getIntensity() const { return intensity; }
    void setIntensity(double intensity) { this->intensity = intensity; }

    // ---- 光源位置与朝向（构建光源相机用） ----
    Vec3 getPosition() const { return position; }
    void setPosition(const Vec3& position) { this->position = position; }

    Vec3 getTarget() const { return target; }
    // target 是目标点坐标，不能做 normalize：看向原点 (0,0,0) 时会被除零
    void setTarget(const Vec3& target) { this->target = target; }

    Vec3 getUp() const { return up; }
    void setUp(const Vec3& up) { this->up = up; }

    Vec3 getRotation() const { return rotation; }
    void setRotation(const Vec3& rotation) { this->rotation = rotation; }

    // ---- 光源投影矩阵（由外部按光源视锥设置） ----
    void setLightProjection(const mat<4, 4, double>& projection) { lightProjection = projection; }
    mat<4, 4, double> getLightProjection() const { return lightProjection; }

    // 依据光源位置、目标点、上方向与旋转构建光源视图矩阵
    bool initLightView();

    mat<4, 4, double> getLightSpaceMatrix() const;

    void setSpotLight(const double fov, const double aspect, const double nearPlane, const double farPlane);
    void setLightProjection_spot();

   private:
    std::string type;
    spotLight spotLight;

    // ---- 光照参数 ----
    Vec3 ambient{0, 0, 0};
    Vec3 diffuse{0, 0, 0};
    Vec3 specular{0, 0, 0};

    double intensity = 1.0;

    Vec3 position{0, 0, 0};
    Vec3 direction = normalize(Vec3(-1, -1, -1));
    Vec3 target = direction;
    Vec3 up{0, 1, 0};
    Vec3 rotation{0, 0, 0};

    modelView lightView;
    mat<4, 4, double> lightProjection;
};
