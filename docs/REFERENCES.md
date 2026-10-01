# 参考与来源

## 本地只读源
- Ghislain JFA：D:/UE5_Projects/GhisJFA_UEProject53_3Jan2024/GhisJFA.uproject
- Blueprint 样例：Content/BP_01、BP_02、BP_03、BP_04
- Niagara 样例：Content/Niagara_01、Niagara_02、Niagara_03、Niagara_04
- 可复用资产：Plugins/GhisJFA；实现逻辑主要在 .uasset，并非现成 C++ / RDG 源码。
- 已有 Compute 学习项目：D:/UE5_Projects/CPPComputeDispatch/Plugins/CharacterDot，可只读借鉴跨帧 RDG 资源模式；它是 5.7 示例，迁移接口必须核对 5.8。

不要直接用 5.8 打开并保存 Ghislain 原项目。若必须加载其资产，选择性复制到 JFA 或独立临时副本，记录复制清单与出处。先理解算法再实现自己的 C++/HLSL 核心。

## 一手算法与说明
- 作者介绍：https://cremuss.artstation.com/projects/QX8rXE
- 作者 JFA 视频：https://www.youtube.com/watch?v=-lEeBwNdfw4
- 原论文与变体：https://www.comp.nus.edu.sg/~tants/jfa.html
- UE RDG 文档：https://dev.epicgames.com/documentation/en-us/unreal-engine/render-dependency-graph-in-unreal-engine
- 具体 API 以 D:/UE5/UE_5.8/Engine/Source 和 Engine/Shaders 为准。

## 来源区分
新增源码、选取的教程资产和 UE 自带资产分别注明；Git 不导入整份参考工程。初始 harness 未复制教程资产，未声称已运行其蓝图。

2026-09-22 intake: inspected the reference Content layout (BP_01–04 and Niagara_01–04, ping-pong RT buffers and distance/outline debug materials) and License.txt. No reference assets or source copied. All JFA project code and generated assets are authored here.

## Crazy Ivy 商品视觉参考（2026-10-01）

- [已归档的商品图、17 张视频原帧和每秒总览](references/crazy-ivy/README.md)，含时间码、来源 URL 与 SHA256。
- [Fab 商品页](https://www.fab.com/listings/5cd4aa95-53ac-47fb-87f9-ffd4719c1156?lang=en)，本次直接访问并审看图库；[页面链接的演示](https://www.youtube.com/watch?v=mb8ndtmWuW0)。
- 视频来自用户提供的 D:/DOWNLOADS 本地 MP4；ffmpeg 提取保持原 1920×1080，无美术加工。参考图用于形态和工作流对照，与本项目运行证据分别标注。
- [旧本机生成与烘焙测试](CRAZY-IVY-COMPARISON.md)针对 0.1.0 功能基线；其小簇结果不能代表商品展示品质。当前美术差距以新增参考审看为准。

- [Fab评价与关联讨论：8条文字评价、5条回复及需求映射](references/crazy-ivy/FAB-FEEDBACK.md)。
- [最新美术与产品完整计划](LIVING-VINES-PRODUCT-PLAN.md)：默认效果、工作流、性能、制作和发布分阶段验收。
