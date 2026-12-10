#pragma once
#include "geometry/matrix/matrix.h"
#include "geometry/vec/Vec.h"

// screenVert 定义在 model/model.h 中，这里只需前置声明即可声明返回类型
struct screenVert;

class camera{
    private:
        //投影属性
        float focalLength;
        double fov;//FOV 视度
        int width, height;

        //摄像机属性
        Vec3 center;//目标点(相机指向的位置，看的位置)
        Vec3 up;//向上向量
        Vec3 position;
        Vec3 rotation;
        mat<3, 3, double> rotationMatrix;//旋转矩阵
        
    public:
        camera(float focalLength, int width, int height);
        camera(Vec3 position, Vec3 center, Vec3 up, Vec3 rotation);
        camera();
        ~camera();

        //获取方向
        Vec3 getDirection(int x, int y) const;
        Vec3 getPosition() const;
        double getFov() const;//获取FOV 视度
        Vec3 getRotation() const;
        mat<3, 3, double> getRotationMatrix() const;
        Vec3 getCenter() const;
        Vec3 getUp() const;
        float getFocalLength() const;
        int getWidth() const;
        int getHeight() const;
        
        //设置属性(位置、旋转、焦距、视口大小)
        void setPosition(Vec3 position);
        void setRotation(Vec3 rotation);
        void setFov();//设置FOV 视度
        void setCenter(Vec3 center);
        void setUp(Vec3 up);
        void setUp(Vec3 up, Vec3 center);
        void setFocalLength(float focalLength);
        void setViewport(int width, int height);
        
        

        //世界坐标到相机坐标
        Vec3 worldToCamera(Vec3 vertex);
        //摄像机坐标到屏幕坐标
        screenVert projectToScreen(Vec3 vertex);
        //世界坐标到屏幕坐标
        screenVert worldToScreen(Vec3 vertex);
};