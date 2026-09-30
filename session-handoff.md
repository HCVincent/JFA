# LivingVines 0.1.0 完成；Crazy Ivy 评估已归档

2026-09-30。当前工作分支 codex/crazy-ivy-review，基线 main/origin/main=c518c9a，origin/HEAD 指向 main。main 已按用户上一请求建立并推送。本次评估仅本地提交，不 push。feat-000..016 全部 done，activeFeature=null、nextAcceptanceFeature=null；不要把下一阶段规划当成正在实现或已完成。

## 本次成果

- 独立竞品工程 D:/UE5_Projects/CrazyIvyReview_58/CrazyIvyReview_58.uproject；Open-CrazyIvy.cmd 打开 UE5.8.2 和原示例。操作见该工程 README.md。
- 使用 D:/DOWNLOADS/Crazy_Ivy_58/Plugins/CrazyIvy_UE58 的选择性副本，共 183 文件、86,349,049 字节；原文件与副本的原始 183 文件再次 SHA256 检查全部一致。参考源只读；额外生成资产在独立评估工程。
- /Game/Review/GrowthLab6 保存两个最终 StaticMesh 植物；各由 900 生长点通过完整蓝图 Create Ivy 生成。冷重开验证 37,296/9,708 顶点、18,648/4,854 三角形，成叶/幼叶/树皮三材质槽。圆柱组只有底部小簇，未验证完整绕柱或自动多 Actor 跨越。
- /Game/Review/SM_BakedFinalCylinder 再次导出已保存。最终 capture-visual exit 0、CRAZY_IVY_VISUAL_RENDER_PASS；三张真实 D3D12 1920×1080 图像审看归档。
- docs/CRAZY-IVY-COMPARISON.md：产品差距、Fab 公开要求、可行架构与验收建议；docs/evidence/crazy-ivy-review.json：精确退出码、失败历史、边界和校验值。docs/evidence/crazy-ivy-review/ 含最终图像、统计、复制清单和自写捕获脚本；没有竞品源码或 uasset 入 JFA Git。

## 验证边界

初次脚本跳过蓝图叶片准备，计过预览 HISM；后来明确纠正。回调保存重入、反射 API、未推进的世界计时器与视口截图挂起均留日志。details / capture-final 在写出部分结果后 shutdown=3221225477，不算干净通过；最终独立正常退出复测保留其失败历史。不要引用 growth.json 的 instances 为叶片数，也不要把某个 PASS 字符串独立于退出码解释。计时受编辑器世界/节流影响，不是两产品性能排名。

本轮 harness exit 0（17 features、3 tests），doctor UE5.8.2 / Win64 VALID、exit 0；已有机器 BuildConfiguration.xml 的 MaxProcessorCount 警告记录在 audit，未改机器设置。产品源码指纹仍为 43c3c79b080d3a8d2ba8bf42de4a22e957fd22bc99cef46c07b9cd77d783c3ba，原有 plugin-full-verification.json 与四份 acceptance 均对应它。本轮不重跑产品 build/GPU gate，也不声称新功能完成。git diff --check 和链接/JSON/资产完整性检查随提交关闭。

## 下一个目标建议

按用户 Fab 目标，先新增通用静态支撑面/简化代理烘焙输入，随后美术预设/方向密度与禁入控制、默认高质量枝叶及发育、静态植物导出。Runtime 实时种植/清除/恢复是已存在的差异化能力。方向场、Space Colonization 和稳定标架作为该路线的方法保留。不要再只增加外围森林布景。

开始下一次实现时再登记一个有依赖和严格证据门槛的新功能，WIP=1。先确认读取本机 UE5.8.2 StaticMesh/编辑器 API；定义拓扑/薄片/断开面/跨接缝规则，处理八邻接槽与 512 祖先深度限制。保留独立 Dijkstra 的 0.002 预算和原四图回归，不截断邻接来制造通过。具体首阶段退出条件见比较报告第 7 节。当前只有评估与规划授权，不将本次 review 写成任意网格输入已实现。

素材授权文件整理或替换放在主要效果完成后的最后收尾。当前无需为此停下效果开发。Fab 上架、价格/销量、Nanite/LOD、其他 UE 版本/平台均不作未测结论。

## 原产品交付与进程

- Plugins/LivingVines：Runtime C++/HLSL/RDG + PCG、BP_LivingVineField 和 LV_Example；原四张地图、美术 Content 与版本标签均保留。
- run-plugin.cmd 打开交互示例。独立蓝图、设置、替换约定见 Plugins/LivingVines/README.md。
- .harness/LivingVines-0.1.0-UE5.8-Win64.zip；已实测 Development 程序在 .harness/LivingVines-game-1790605028062/Windows/LivingVinesHost.exe。
- 既有完整 gate：9 真 D3D12 Automation、158 交互断言、4 图重开、4 清单与插件 gate；BuildPlugin 三目标编译，新宿主与 Development 游戏各 29 项实测。Shipping 只编译。
- 本次评估脚本/渲染均已退出。独立评估工程 Saved/Review 保存全日志和 *.result.json；不要操作其他用户工程或 A32。
- exec_command 的 CET 故障仍用 Node REPL child_process.execFile 作为备用；长进程由新工程 Scripts/run.cjs 保存日志/退出码。
