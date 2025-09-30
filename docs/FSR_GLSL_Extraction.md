# FSR GLSL 提取指引

## 源码
FidelityFX-FSR 1.0 源码仓库：
https://github.com/GPUOpen-Effects/FidelityFX-FSR.git

## 目标
从 FidelityFX-FSR 源码中整理出可在 Cemu 使用的单个 GLSL 片段着色器，实现 AMD FSR 1.0 的两阶段处理（EASU + RCAS），便于直接集成到 `RendererOutputShader` 的 `s_fsr_shader_source`。

## 输出 Shader 的职责
1. **接收必要参数**
   - 源纹理（游戏原始分辨率）与对应的采样器句柄。
   - 源分辨率、原生分辨率、目标输出分辨率三组 `vec2`（与现有传参保持一致）。
   - 可选的 RCAS 锐化强度（单个 `float`，若未暴露则使用默认常量）。

2. **执行 EASU 上采样**
   - 根据传入的尺度信息构建 EASU 常量 (`FsrEasuCon`)。
   - 对当前片段位置的 UV 进行边缘自适应采样 (`FsrEasu`)，生成上采样后的颜色值。

3. **执行 RCAS 锐化**
   - 使用同一片段的上采样结果调用 `FsrRcasCon` / `FsrRcas` 完成对比度自适应的锐化处理。
   - 支持禁用锐化（例如锐化强度为 0 时直接返回 EASU 结果）。

4. **输出最终颜色**
   - 将 RCAS 或 EASU 结果写入 `colorOut0`，兼容现有的 GL/VK uniform 布局。
   - 保持色彩空间、gamma 与输入一致，不额外进行 tonemap/颜色变换。

## 实施建议
- 在整理 shader 时保留 MIT 许可声明；最终字符串可直接放入 `RendererOutputShader::s_fsr_shader_source`。
- 如果原代码使用 `textureGather` 等高级指令，需要根据 Cemu 支持的 GLSL 版本调整或提供宏替代。
- 确保 shader 中的宏/函数命名与 Cemu 现有命名空间不冲突，必要时添加前缀。
- 本指引只约束输出 shader 的行为，具体细节（如常量生成方式、宏定义组织）可在阅读源仓库后自行裁剪。