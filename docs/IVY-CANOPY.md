# 常春藤叶冠返工（M2，实施中）

本样段按 [美术重设计](IVY-ART-REDESIGN.md) 实施。它是 UE 中可生长、清除、恢复和重演的植物；[目标图](references/ivy-art-target/target-v1.png) 是 AI 概念图，不是验收截图。M2 仍未完成美术验收，原四支撑、独立宿主、Cook 和静态对照门槛保留。

## 打开样段

- 中性对照：`/LivingVines/Examples/CinematicStudy/LV_IvyCanopy`。同一 300 × 300 cm 墙面，固定种子 317 / 911 / 2027，各一株。
- 石墙摄影：`/LivingVines/Examples/CinematicStudy/LV_IvyCourtyard`。使用同一配方；扩大背景仅用于构图，不是新增可生长支撑。近景镜头会裁切植株，完整轮廓以中性对照为准。
- 四支撑对照：`/LivingVines/Examples/CinematicStudy/LV_CanopySupports`，转角、窗洞、圆柱、拱券，共八株。
- 新预设：`DA_CanopySparse` / `DA_CanopyDense` / `DA_CanopyLedge`。Ledge改变主方向；Sparse/Dense目前主要改变分枝和承叶节奏，习性差异还需美术打磨。旧 `LV_IvyFoliage`、自然裸枝图和原游戏地图保留。

编辑器开启 Show Plugin Content 后可在上述路径打开地图，Play 后左键种植、右键清除、B 切换持续清空/自动恢复、Space 暂停、R 重置。默认一根上限；清到根部后可再次种植。空间短枝的清除 API 是 `ClearAtWorldPosition`，示例右键使用 `RaycastGrowth` 拾取较近的短枝；左键仍用 `RaycastSurface` 在支撑上种植。

```powershell
node scripts/ivy-canopy.mjs build --suffix=73214
node scripts/ivy-canopy.mjs assets
node scripts/ivy-canopy.mjs supports-assets
node scripts/ivy-canopy.mjs preview
node scripts/ivy-canopy.mjs audit
node scripts/ivy-canopy.mjs supports
node scripts/ivy-canopy.mjs video
node scripts/ivy-canopy.mjs bake
node scripts/ivy-canopy.mjs bake-reopen
node scripts/ivy-canopy.mjs tests
node scripts/ivy-canopy.mjs host
node scripts/ivy-canopy.mjs audit --host
node scripts/ivy-canopy.mjs supports --host
node scripts/ivy-canopy.mjs package
node scripts/ivy-canopy.mjs audit --package
node scripts/ivy-canopy.mjs supports --package
```

`assets` 会重新生成这两张样段地图与新材质，保留旧地图；在编辑这些自动生成样段前请另存地图。`build` 的 suffix 用于保留已经打开的旧编辑器 DLL。运行结果、退出码、日志和截图保存在 `.harness/runs/`，索引为 `.harness/ivy-canopy-state.json`。Preview 是形态诊断，不能代替完整产品验证。

`video` 输出真实帧组成的叶片展开和整株生长视频，固定模拟60Hz、每6帧采样一张、以10fps编码，维持实际模拟时长。`bake-reopen` 在独立进程加载保存的网格，以近景和整株两组画面对照动态结果。对照隔离时间缓存并固定LOD0，不能作为通常游戏视图的性能结果。`host` 创建新的无JFA内容宿主；`package` 执行真实Cook，三张新地图均进入打包清单。

大体积构建输出可通过环境变量 `JFA_VALIDATION_ROOT` 指定空余空间充足的目录；仓库、运行日志与状态索引仍留在原处。BuildPlugin先复制源码和必要资源，排除Binaries/Intermediate等可再生成缓存。本轮D:写满后改用C:用户Temp/JFA-CanopyValidation，并无损压缩旧验证宿主的Intermediate释放空间；没有删除旧源码、资产或Saved证据。

## 本轮结构变化

`NaturalCanopy` 是显式启用的新配方。长主轴和侧枝使用较疏的几何采样，为承叶短枝留出每根 2048 个节点预算。较细枝条可以进入主轴间的空隙；新增短枝层级，成熟叶片主要在末端芽尖缩小。随机仍由根身份、配方种子和枝身份确定。

后续形态修正保留一段连续转向并降低主轴的拉直权重；将部分主干芽分配给短而细的承叶侧轴，并调整它们之后的芽间距，使长枝扩展与局部叶团分工。旧NaturalSurface/Legacy的随机序列保持原路径。中性样段的固定种子、叶尺寸、预设及镜头没有为这次形态对照改变。

二、三级短枝沿已经通过拓扑约束的表面路径向外弯出，最大中心离面高度 34 cm；叶片会再向外伸出。短枝有真实相连几何、父节点和独立生命状态。其生存取决于真实表面母枝、祖先生命、出生时刻及三维笔刷记录，而非把整根离面枝条继续映射到下面的墙面覆盖值。连续笔划通过空间线段距离清除；持续按住笔刷保留已经发生的退缩，不会每帧把退缩计时归零。

这只是受限的近墙短枝，不代表完成 M3 的任意障碍、自由长垂挂或重新附着。碰撞与禁入区沿生成路径检查；密集叶片仍可能互相交叠，近景需要继续审查。

根部最初一圈几何完全埋入支撑，前三段逐渐露出，避免近景看到截断圆柱的底面。灰墙和石墙分别保存并冷重开检查：调用SaveMap写出另一张图后必须显式加载副本，不能假定编辑器已经切换当前保存目标。

## 叶片与材质

从已有照片图集的五个不同绿色叶轮廓制作五种网格，再增加一个较小、曲率不同的嫩叶变体，共六个网格，每个三档 LOD。不是六张独立摄影素材。几何截面从原始 alpha 读取，源纹理不改写；可复现截面数据在 `scripts/data/ivy-leaf-profiles.json`。

叶片资产约 6.4–10.8 cm 主脉长度，实例还受预设、叶龄与稳定随机尺度影响。各变体 UV 记录自己的图集位置；静态烘焙使用对应的新材质解码。`LeafVariants` 支持在原 A/B 之外增加最多六个网格，录制和重演保存整个池。

新的石墙贴图只从 A32 选择性复制三份资源，来源/大小/哈希见 [素材记录](evidence/ivy-canopy/stone-intake.json)。A32 工程保持只读。素材授权文件整理或替换继续放在效果定稿之后。

## 验证与当前边界

新增检查覆盖三个种子的 PCG 装配、真实空间厚度、暂停、离墙清除而母枝存活、长按清除、自动恢复、根容量回收、重新种植、六网格池录制和前后跳转的 GPU 状态对照。每次变更仍需当前指纹的验证；旧阶段绿色结果不会自动继承。

美术归档与视觉通过分离。新 `visual-decision.json` 必须明确记录审看结论、产品指纹以及全部图像/视频哈希。缺少审看、图像更换或删除、产品变化都会撤销通过。测试数量、材质分辨率和概念图不能作为影视级效果成立的证据。
