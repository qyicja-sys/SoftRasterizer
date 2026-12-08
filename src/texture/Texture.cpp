#include "Texture.h"
#include "matrix/matrix.h"
#include "vec/Vec.h"
#include "vertex/Vertex.h"
#include <algorithm>
#include <vector>

bool Texture::load(const std::string& filename) {
    if (!image.read_tga_file(filename)) {
        return false;
    }

    width = image.width();
    height = image.height();
    return true;
}

TGAColor Texture::sample(const Vec2& uv) const {
    // 贴图未加载时宽高为 0，直接返回白色，避免用无效尺寸计算采样坐标
    if (width <= 0 || height <= 0) {
        return TGAColor{255, 255, 255, 255};
    }

    double u = 0, v = 0;
    switch(wrapMode){
        case WrapMode:: Clamp:
            u = std::clamp(uv.x, 0.0, 1.0);
            v = std::clamp(uv.y, 0.0, 1.0);
            break;
        case WrapMode:: Repeat:
            //后续实现
            break;
        case WrapMode:: Mirror:
            //后续实现
            break;
    }
    // OBJ 的 v=0 在纹理底部，而 TGAImage 读取后第 0 行是图像顶部，这里翻转 v 轴对上方向
    int x = static_cast<int>(std::round(u * (width - 1)));
    int y = static_cast<int>(std::round((1.0 - v) * (height - 1)));
    return image.get(x, y);
}

Vec3 Texture::calculateNormal(const std::vector<Vertex>& clip, const Vec3& fragNormal, const Vec2& fragUV) const {
    if (clip.size() != 3) {
        return fragNormal;
    }
    Vec3 vert[3] = {clip[0].worldPos, clip[1].worldPos, clip[2].worldPos};
    Vec2 uv[3] = {clip[0].textureUV, clip[1].textureUV, clip[2].textureUV};

    Vec3 E1 = vert[1] - vert[0];
    Vec3 E2 = vert[2] - vert[0];

    Vec2 deltaUV1 = uv[1] - uv[0];
    Vec2 deltaUV2 = uv[2] - uv[0];

    mat<3,2,double> E = {E1,E2};
    mat<2,2,double> U = {deltaUV1,deltaUV2};
    if(U.determinant() == 0.0){
        return Vec3(0.0, 0.0, 0.0);
    }

    mat<3,2,double> tb = E * U.inverse();
    Vec3 T = tb[0];
    Vec3 B = tb[1];

    Vec3 frag_T = normalize(T - fragNormal*(fragNormal * T));
    Vec3 frag_B = normalize(B - fragNormal*(fragNormal * B) - frag_T*(frag_T * B));

    mat<3,3,double> TBN = {frag_T, frag_B, fragNormal};
    // 这里必须用片元的纹理坐标采样法线贴图，不能用屏幕像素坐标
    TGAColor color = sample(fragUV);
    Vec3 N_tangent(color[2] / 255.0 * 2.0 - 1.0,
                   color[1] / 255.0 * 2.0 - 1.0,
                   color[0] / 255.0 * 2.0 - 1.0
    );
    N_tangent = normalize(N_tangent);

    return TBN * N_tangent;
}

int Texture::getWidth() const {
    return width;
}
int Texture::getHeight() const {
    return height;
}
