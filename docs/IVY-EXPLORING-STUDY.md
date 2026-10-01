# 多枝梢贴附生长：第三步的第一版

2026-10-02，延续 [原始资产/场景隔离诊断](IVY-ASSET-ISOLATION.md)。**已开始用自身架构重做生成方式，但尚未复现 Crazy Ivy 的完整行为，也未达到影视级美术目标。** M2 唯一进行中，原六条验收不变。

## 已实现

新增可选 `Exploring Growth`，默认关闭，旧地图和配方保留。开启后，多个活跃枝梢轮流走一步，再让新芽加入下一轮；继续使用已有的真实三角面贴附、禁入区域和空间占用，不按先完成主轴再填满侧枝的顺序消耗全部预算。

分枝记录母枝和具体连接样本，探索长枝与承叶短枝共用原来的每根 2,048 节点预算。子枝半径由生成结束后的母枝实际渐细半径推导，避免细梢接出更粗的枝。固定种子确定全部随机过程；不同根之间的规划独立。几何规划仍在 C++，生长/清除/恢复和生命周期仍由现有 GPU 模拟负责。

CPU 夹具实测 2,048 节点、95 枝，其中 40 条超过 20 个样本、76 条高阶枝超过 8 个样本。它证明预算能分给多个枝梢，不是植物真实度评分，也不是运行时性能预算通过。

## 同场景实图与结论

以下为新生成模式搭配 Crazy Ivy 原始叶片/材质的冻结对照，原墙、镜头、灯光、起点和叶片数量控制流程不变。新旧生成方式的几何本身有意不同。

![多枝梢墙面](evidence/ivy-asset-isolation/scene-exploring/reference-front-317.png)

![多枝梢环形支撑](evidence/ivy-asset-isolation/scene-exploring/reference-front-911.png)

新枝梢方向和分枝分布有所改变，但墙面仍呈枝条串，叶群厚度、覆盖节奏和檐口垂落不足。**判断置信度高：换资产、修复支撑和改变预算顺序后，剩余差距仍不能靠灯光或一张近景解决。** 此版本没有自由离面、重力垂挂、重新接触；现有离面承叶短枝仍属于上一版的受限叶冠表现。

原场景的三个选定案例使用 `max_number=10000`、`density_multiplier=3`，墙的 LeafDensity 约 0.712，环和房屋为 1。这里的 10,000 是参数上限，不是已测得的实际点数；3 是采样次数，不保证三倍最终叶数。与本项目 2,048 节点/根和较高细分叶片相比，密度和资源预算策略也是差距来源。来源见 [迁移时保存的实际属性](evidence/ivy-asset-isolation/scene-migration.json)。不能通过直接放大预算宣称艺术或性能问题已解决。

## 验证

- build73229 成功；26 项真实 D3D12 Automation 通过，包括确定性、不同种子、明确父枝连接、母枝渐细、禁入区域、断开表面隔离和硬预算。
- 新灰墙夹具 32 项运行检查通过：暂停保持 GPU 数据、空间清除、恢复、根部清除释放名额、再种、记录和重演，重演几何完全一致、GPU 差异小于原 0.003 阈值。
- 原场景的新模式成熟冻结对照 15 项通过，保留旧模式及两组新模式实图。
- 10 秒静态快照含 320 片可见叶；冷重开近景/整株 IoU 为 0.985524 / 0.986592，色差 MAE 为 1.235883 / 1.178480，原阈值 0.96 / 4 不变。冷加载报告中的零创建计数表示没有重新创建网格，不能读作实际空场景；实际非空图像和前景像素已检查。
- 原始检查点：[日志、命令、退出码、指纹、图像和性能](evidence/ivy-exploring/checkpoint.json)。不同阶段的源指纹分别保存；独立宿主/Cook 尚未对这版重跑，完整产品验收不通过。

## 打开与复现

`/Game/Diagnostics/CrazyIvy/LV_ExploringIvy` 是原参考场景；`LV_ExploringNeutral` 是原三种子灰墙/石墙夹具。两张地图默认使用我们自己的动态叶片，可继续实际交互。预设为同目录的 `DA_ExploringIvy`。旧编辑器进程需要重开才能加载新的 C++ DLL；本次没有关闭用户原编辑器。

```powershell
node scripts/ue.mjs launch /Game/Diagnostics/CrazyIvy/LV_ExploringIvy
node scripts/leaf-study.mjs whole-audit --exploring
node scripts/leaf-study.mjs bake-reopen --exploring
$env:IVY_SCENE_MAP='/Game/Diagnostics/CrazyIvy/LV_ExploringIvy'
node scripts/asset-isolation.mjs scene-capture
```

## 精确下一步

实现带碰撞验证的贴附/脱离/重力/再接触状态，先在屋檐和空心管上证明形态与防穿透，再调整叶群密度、叶型/大小/姿态/颜色的相关变化和远近两档资源。原始参考叶片仍需接入我们的动态材质约定才能作为可交互资源使用。随后把这些结果接到蓝色骨架预览、修剪、方向锚点和独立障碍工作流。Fab 评论继续按 [已归档反馈](references/crazy-ivy/FAB-FEEDBACK.md) 对照；素材文件收尾维持最低优先级。
