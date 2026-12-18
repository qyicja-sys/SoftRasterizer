# SoftRasterizer

SoftRasterizer is a C++17 renderer that turns OBJ meshes into images entirely on the CPU. It clips triangles in homogeneous coordinates, tests visibility with a depth buffer and interpolates surface attributes with perspective correction. Phong lighting, tangent-space normal maps, shadow maps and screen-space ambient occlusion (SSAO) bring out surface detail and contact shadows.

<p align="center">
  <a href="docs/perf/800G.png"><img src="docs/perf/800G.png" width="560" alt="Diablo on a checkerboard floor with normal mapping, cast shadows and filtered ambient occlusion"></a>
  <br><strong>G · Full render with filtered SSAO / 完整渲染（含 AO 模糊）</strong>
</p>

### From depth to lighting · 渲染效果对照

Each image uses the same camera and light at 800 × 800. Compare the shoulders in C and D, then follow the shadow across the floor in E and the shading around the feet in F. Click any image for the full resolution.

<table>
<tr>
  <td align="center" width="33%"><a href="docs/perf/800A.png"><img src="docs/perf/800A.png" alt="A · Depth / 深度"></a><br><strong>A · Depth / 深度</strong></td>
  <td align="center" width="33%"><a href="docs/perf/800B.png"><img src="docs/perf/800B.png" alt="B · Diffuse texture / 漫反射贴图"></a><br><strong>B · Diffuse texture / 漫反射贴图</strong></td>
  <td align="center" width="33%"><a href="docs/perf/800C.png"><img src="docs/perf/800C.png" alt="C · Phong / 光照"></a><br><strong>C · Phong / 光照</strong></td>
</tr>
<tr>
  <td align="center" width="33%"><a href="docs/perf/800D.png"><img src="docs/perf/800D.png" alt="D · Normal map / 法线贴图"></a><br><strong>D · Normal map / 法线贴图</strong></td>
  <td align="center" width="33%"><a href="docs/perf/800E.png"><img src="docs/perf/800E.png" alt="E · Shadow map / 阴影贴图"></a><br><strong>E · Shadow map / 阴影贴图</strong></td>
  <td align="center" width="33%"><a href="docs/perf/800F.png"><img src="docs/perf/800F.png" alt="F · SSAO / 环境光遮蔽"></a><br><strong>F · SSAO / 环境光遮蔽</strong></td>
</tr>
</table>

These stills come from the `codex/render-experiments` branch. The GIF below shows the separate video demos.

<details>
<summary>Pipeline animation · 渲染阶段动画</summary>

![Wireframe through SSAO](docs/stages-demo.gif)

[Video demo source and clips · 视频演示代码与素材](https://github.com/qyicja-sys/SoftRasterizer/tree/video-display)

</details>

## Why I built this

Computer graphics is the field I enjoy most, and I wanted to understand it from the inside rather than treat the GPU as a black box. Writing a rasterizer by hand is the best exercise I know: every matrix, every interpolation weight and every depth comparison has to be justified.

So this is a learning project first. It is not optimized for production, and it is not a wrapper around an existing engine. The point is to see, stage by stage, how a triangle on screen is really made.

## Pipeline stages

On the `video-display` branch, `--stage` selects one of these demos.

| Stage | Content |
| --- | --- |
| 1 | Bresenham line drawing |
| 2 | Triangle rasterization with a z-buffer |
| 3 | Camera and graphics pipeline: model-view, perspective, clipping, viewport |
| 4 | Phong lighting, in both smooth (vertex normal) and flat (face normal) shading |
| 5 | Materials and lighting, step by step: diffuse texture, smooth shading, tangent-space normal map, shadow map |
| 6 | SSAO with hemisphere sampling and blur |
| 7 | Depth buffer visualization (near bright, far dark) |
| 8 | Wireframe rendering |

Stages 3, 4 and 5 have sub-stages (`3.1`–`3.4`, `4.1`–`4.2`, `5.1`–`5.4`) so each effect can be compared against the previous one in a video.

## Build & run

Build with CMake and MinGW (C++17). Only the video demos require FFmpeg.

```bash
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

Run from the repository root, because model and output paths are relative:

```bash
mkdir -p out
# Render a single frame to out/scene.tga
./build/bin/SoftRasterizer
```

The following commands and options apply only to the `video-display` branch.

```bash
# Render all demo stages to out/stages
./build/bin/SoftRasterizer --stage all

# Render one stage, or resume the SSAO video from second 16
./build/bin/SoftRasterizer --stage 6 --start 16
```

| Option | Meaning |
| --- | --- |
| `--stage` | `1`–`8`, `3.1`–`3.4`, `4.1`–`4.2`, `5.1`–`5.4`, or `all` |
| `--frames N` | Render only the first N frames of a stage |
| `--start S` | Skip S seconds into the orbit (angles stay aligned with the full video) |
| `--segment N` | Frames per segment; long videos are encoded in chunks and concatenated |
| `--ffmpeg PATH` | Path to `ffmpeg.exe`; falls back to `ffmpeg` on `PATH` |

## Implementation notes

- **No graphics library.** The core is a small TGA image type plus my own rasterizer; models are OBJ files loaded and transformed by hand.
- **Video as a side output.** `VideoWriter` spawns `ffmpeg.exe` as a child process and pipes raw BGR frames to its stdin, so the renderer itself does not link FFmpeg.
- **MinGW-friendly.** The project targets 32-bit MinGW, where `std::filesystem` from GCC 8.1 is unavailable, so directory creation and path handling use small Win32 helpers instead.
- **Deterministic colors.** Per-face colors are hashed, so triangles keep the same color across frames and videos do not flicker.

## A note on AI assistance

I used AI tools only to correct grammar and wording in comments and documentation. The design, the algorithms and the implementation are my own work. Learning graphics by writing it yourself is the whole point of this project, so I deliberately kept the code hand-written.

## Acknowledgements

This project would not exist without [**ssloy/tinyrenderer**](https://github.com/ssloy/tinyrenderer) by Dmitry V. Sokolov. Its step-by-step approach to building a renderer, as well as the `diablo3_pose` model used here, gave me the starting point and the courage to go through the pipeline myself. Thank you.

## License

To be determined.

<details>
<summary><strong>中文说明</strong></summary>

SoftRasterizer 是一个用 C++17 编写的 CPU 软件光栅化渲染器。从读取 OBJ 模型到输出 TGA 图像，整个过程都在 CPU 上完成。渲染器先在齐次空间裁剪三角形，通过深度测试确定可见表面，再用透视校正插值计算纹理坐标和法线，最后结合 Phong 光照、切线空间法线贴图、阴影贴图和屏幕空间环境光遮蔽（SSAO）生成画面。

页首七张图来自 `codex/render-experiments` 分支，使用相同的机位、光源和 800 × 800 分辨率。对比 C、D 两图可以观察肩部的法线细节，E 图展示投影，F、G 两图可对比脚边环境光遮蔽在模糊前后的差别。点击图片可查看原图。

演示代码与视频位于 [`video-display`](https://github.com/qyicja-sys/SoftRasterizer/tree/video-display) 分支。

## 为什么做这个项目

我出于对图形学的喜爱和学习的目的开始写这个项目。比起把 GPU 当作黑盒，我更想弄清楚它内部到底做了什么。手写一个光栅化器是最好的练习：每一个矩阵、每一个插值权重、每一次深度比较，都必须能讲清楚原因。

所以这首先是一个学习项目，不追求生产级的性能，也不是对现成引擎的封装。目标是一步一步看清屏幕上的一个三角形究竟是怎样被画出来的。

## 管线阶段

在 `video-display` 分支中，可通过 `--stage` 选择以下演示阶段。

| 阶段 | 内容 |
| --- | --- |
| 1 | Bresenham 画线 |
| 2 | 带深度缓冲的三角形光栅化 |
| 3 | 相机与图形管线：模型视图、透视投影、裁剪、视口 |
| 4 | Phong 光照：平滑着色（顶点法线）与平面着色（面法线） |
| 5 | 材质与光照逐步递进：漫反射贴图、平滑着色、切线空间法线贴图、阴影贴图 |
| 6 | SSAO：半球采样与模糊 |
| 7 | 深度缓冲可视化（近亮远暗） |
| 8 | 线框渲染 |

阶段 3、4、5 都拆成了子阶段（`3.1`–`3.4`、`4.1`–`4.2`、`5.1`–`5.4`），方便在视频里逐个对比效果。

## 构建与运行

使用 CMake（C++17）和 MinGW 构建，视频编码依赖一个独立的 `ffmpeg.exe`。

```bash
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

请在仓库根目录运行（模型和输出路径都是相对路径）：

```bash
mkdir -p out
./build/bin/SoftRasterizer              # 无参数：渲染单帧 out/scene.tga

# 以下命令仅适用于 video-display 分支
./build/bin/SoftRasterizer --stage all  # 渲染全部演示阶段到 out/stages
./build/bin/SoftRasterizer --stage 6 --start 16  # 从第 16 秒继续渲染 SSAO 视频
```

## 实现说明

- **不依赖图形库**：核心是自己写的光栅化器和简单的 TGA 图像类型，OBJ 模型也由自己加载和变换。
- **视频只是副产物**：`VideoWriter` 以子进程方式启动 `ffmpeg.exe`，把原始 BGR 帧写入它的标准输入，渲染器本身不链接 FFmpeg。
- **适配 MinGW**：项目使用 32 位 MinGW，GCC 8.1 的 `std::filesystem` 不可用，因此目录创建和路径处理用了少量 Win32 API 实现。
- **颜色稳定**：每个三角面的颜色由哈希决定，逐帧保持一致，视频不会闪烁。

## 关于 AI 辅助

我只用 AI 工具修改注释和文档中的语法与措辞问题，设计、算法和实现全部由我本人完成。这个项目的意义就是亲手把图形学写一遍，所以我刻意保持了代码的手写性质。

## 致谢

感谢 Dmitry V. Sokolov 的 [**ssloy/tinyrenderer**](https://github.com/ssloy/tinyrenderer)。它循序渐进的讲解方式，以及本项目使用的 `diablo3_pose` 模型，给了我起点和亲手走完整个管线的勇气。

## 许可证

待定。

</details>
