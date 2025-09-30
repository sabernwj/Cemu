# FSR 集成指南

## 1. 概述
- **目标**：在现有 Linear、Bicubic、Hermite、Nearest Neighbor 滤镜之外，新增 AMD FidelityFX Super Resolution 1.0 作为可选上采样滤镜。
- **范围**：沿用当前的输出管线（RendererOutputShader、LatteRenderTarget），不改变图形包优先级和全屏缩放的判断逻辑。
- **许可**：FSR 1.0 采用 MIT 许可证，引入源码时需保留原始版权声明。

## 2. 枚举、配置、界面
1. 在 `src/config/CemuConfig.h:83` 的 `UpscalingFilter` 中追加 `kFsrFilter` 枚举值。
2. 默认值无需调整；配置读写代码会自动兼容新增枚举。
3. 在 `src/gui/wxgui/GeneralSettings2.cpp:381` 的 RadioBox 选项数组中插入 “FSR”，并确保索引与枚举值对应，同时考虑下采样列表是否也需要补充。
4. 若项目使用多语言，需要在对应 PO 文件中增加 “FSR” 的翻译。

## 3. 着色器资源
- 在 `RendererOutputShader`（`RendererOuputShader.h`）声明下列静态成员：
  - `static RendererOutputShader* s_fsr_shader;`
  - `static RendererOutputShader* s_fsr_shader_ud;`
  - `static const std::string s_fsr_shader_source;`
- 在 `RendererOuputShader.cpp` 定义 `s_fsr_shader_source`，将 FSR GLSL（包含 EASU + RCAS）放入 `R"(`…`)"` 字符串中，同时保留 AMD MIT 版权说明。
- 在 `RendererOutputShader::InitializeStatic()`/`ShutdownStatic()` 中分别创建和释放 FSR 着色器，写法参考现有的 bicubic/hermite 初始化 `RendererOuputShader.cpp:305`。
- 如需后续暴露 RCAS 锐化强度，可预留 uniform；初期可使用 AMD 推荐默认值。

## 4. 参数传递
- FSR 依赖源图和目标图尺寸，可直接复用 `SetUniformParameters` 传入的 `textureSrcResolution`、`nativeResolution`、`outputResolution`（`RendererOuputShader.cpp:145`）。
- 若官方 GLSL 需要额外常量，可在 OpenGL/Vulkan 两条路径中同步扩展 uniform 或 push constant。

## 5. LatteRenderTarget 对接
1. 在 `LatteRenderTarget_copyToBackbuffer`（`src/Cafe/HW/Latte/Core/LatteRenderTarget.cpp:934`）的滤镜分支追加 FSR 逻辑：
   - 选择 `RendererOutputShader::s_fsr_shader` 或 `s_fsr_shader_ud`，取决于 `renderUpsideDown`。
   - 将 `filter` 设为 `LatteTextureView::MagFilter::kLinear`，因为采样重建在着色器中完成。
2. 不额外判断分辨率比，保持与其它滤镜同一级别，交由用户选择。
3. 图形包若提供自定义 output/upscaling shader，仍优先使用图形包版本，逻辑保持不变。

## 6. 渲染后端注意事项
- **OpenGL**：保证传入 `useLinearTexFilter = true`，从而使用 `GL_LINEAR` 采样 `OpenGLRenderer.cpp:618`。无需额外改动。
- **Vulkan**：同样沿用线性采样器，`backbufferBlit_createDescriptorSet` 会根据该标记挑选 sampler（`VulkanRenderer.cpp:3106`）。
- 若 FSR 实现要求 GLSL 4.50，可视情况调低语法或提升当前 shader 版本声明（默认是 430）。

## 7. 图形包交互
- 图形包提供的 `output.glsl` / `upscaling.glsl` / `downscaling.glsl` 仍然覆盖内置滤镜，FSR 不改变此优先级 `src/Cafe/GraphicPack/GraphicPack2.cpp:1127`。

## 8. 测试清单
- 分别在 OpenGL 与 Vulkan 渲染器下编译运行。
- 在窗口/全屏/Pad 模式下测试常见缩放比例（720p→1080p、1080p→4K 等）。
- 验证截图、ImGui、键盘/报错覆盖层正常显示（`LatteRenderTarget.cpp:952`）。
- 切换滤镜并重启程序，确认配置能够正确保存与恢复。

## 9. 许可与文档
- 将 AMD 的 MIT 许可证文本存放在项目中（例如 `src/Cafe/HW/Latte/Renderer/FSR_LICENSE.txt`）。
- 集成完成后，在用户文档或发行说明中提及新增的 FSR 选项。