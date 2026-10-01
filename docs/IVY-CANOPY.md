# 常春藤叶冠返工（M2，实施中）

本样段按 [美术重设计](IVY-ART-REDESIGN.md) 实施。它是 UE 中可生长、清除、恢复和重演的植物；[目标图](references/ivy-art-target/target-v1.png) 是 AI 概念图，不是验收截图。M2 仍未完成美术验收，原四支撑、独立宿主、Cook 和静态对照门槛保留。

## 打开样段

- 中性对照：`/LivingVines/Examples/CinematicStudy/LV_IvyCanopy`。同一 300 × 300 cm 墙面，固定种子 317 / 911 / 2027，各一株。
- 石墙摄影：`/LivingVines/Examples/CinematicStudy/LV_IvyCourtyard`。使用同一配方；扩大背景仅用于构图，不是新增可生长支撑。近景镜头会裁切植株，完整轮廓以中性对照为准。
- 新预设：`DA_CanopyDense`。旧 `LV_IvyFoliage`、自然裸枝图和原游戏地图保留。

编辑器开启 Show Plugin Content 后可在上述路径打开地图，Play 后左键种植、右键清除、B 切换持续清空/自动恢复、Space 暂停、R 重置。默认一根上限；清到根部后可再次种植。空间短枝的清除 API 是 `ClearAtWorldPosition`，示例右键使用 `RaycastGrowth` 拾取较近的短枝；左键仍用 `RaycastSurface` 在支撑上种植。

```powershell
node scripts/ivy-canopy.mjs build --suffix=73206
node scripts/ivy-canopy.mjs assets
node scripts/ivy-canopy.mjs preview
node scripts/ivy-canopy.mjs audit
node scripts/ivy-canopy.mjs bake
node scripts/ivy-canopy.mjs bake-reopen
```

`assets` 会重新生成这两张样段地图与新材质，保留旧地图；在编辑这些自动生成样段前请另存地图。`build` 的 suffix 用于保留已经打开的旧编辑器 DLL。运行结果、退出码、日志和截图保存在 `.harness/runs/`，索引为 `.harness/ivy-canopy-state.json`。Preview 是形态诊断，不能代替完整产品验证。

## 本轮结构变化

`NaturalCanopy` 是显式启用的新配方。长主轴和侧枝使用较疏的几何采样，为承叶短枝留出每根 2048 个节点预算。较细枝条可以进入主轴间的空隙；新增短枝层级，成熟叶片主要在末端芽尖缩小。随机仍由根身份、配方种子和枝身份确定。

二、三级短枝沿已经通过拓扑约束的表面路径向外弯出，最大中心离面高度 34 cm；叶片会再向外伸出。短枝有真实相连几何、父节点和独立生命状态。其生存取决于真实表面母枝、祖先生命、出生时刻及三维笔刷记录，而非把整根离面枝条继续映射到下面的墙面覆盖值。连续笔划通过空间线段距离清除；持续按住笔刷保留已经发生的退缩，不会每帧把退缩计时归零。

这只是受限的近墙短枝，不代表完成 M3 的任意障碍、自由长垂挂或重新附着。碰撞与禁入区沿生成路径检查；密集叶片仍可能互相交叠，近景需要继续审查。

## 叶片与材质

从已有照片图集的五个不同绿色叶轮廓制作五种网格，再增加一个较小、曲率不同的嫩叶变体，共六个网格，每个三档 LOD。不是六张独立摄影素材。几何截面从原始 alpha 读取，源纹理不改写；可复现截面数据在 `scripts/data/ivy-leaf-profiles.json`。

叶片资产约 6.4–10.8 cm 主脉长度，实例还受预设、叶龄与稳定随机尺度影响。各变体 UV 记录自己的图集位置；静态烘焙使用对应的新材质解码。`LeafVariants` 支持在原 A/B 之外增加最多六个网格，录制和重演保存整个池。

新的石墙贴图只从 A32 选择性复制三份资源，来源/大小/哈希见 [素材记录](evidence/ivy-canopy/stone-intake.json)。A32 工程保持只读。素材授权文件整理或替换继续放在效果定稿之后。

## 验证与当前边界

新增检查覆盖三个种子的 PCG 装配、真实空间厚度、暂停、离墙清除而母枝存活、长按清除、自动恢复、根容量回收、重新种植、六网格池录制和前后跳转的 GPU 状态对照。每次变更仍需当前指纹的验证；旧阶段绿色结果不会自动继承。

美术归档与视觉通过分离。新 `visual-decision.json` 必须明确记录审看结论、产品指纹以及全部图像/视频哈希。缺少审看、图像更换或删除、产品变化都会撤销通过。测试数量、材质分辨率和概念图不能作为影视级效果成立的证据。
