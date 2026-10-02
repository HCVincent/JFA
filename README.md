# MYCELIUM — A study in living light

UE 5.8.2 / C++ / HLSL / RDG + PCG。项目包含平面发光菌毯、实体藤蔓、UNDERSTORY 林下场景及 SYLVA / ASCENT 墙面树干场景四套地图。藤蔓采用连续枝条几何、真实叶片网格、树皮贴图、苔藓石和地表材质；生长、抑制和恢复由真实 GPU 状态驱动。当前曲面根部修复见 [实机画面](docs/evidence/root-visual-review.md) 和 [运行验证](docs/evidence/root-validation.md)。旧曲面版本保留标签 surface-garden-v1。地面阶段保留标签 understory-ground-v2（c1afca3）。

## 插件与蓝图

LivingVines 位于 [Plugins/LivingVines](Plugins/LivingVines/README.md)，提供独立的 BP_LivingVineField 和示例地图 /LivingVines/Examples/LV_Example。双击 run-plugin.cmd 可启动交互示例。插件核心不接管相机或玩家输入；多个区域分别维护模拟与 GPU 资源。原森林展示场景保留，原根部修复检查点为 surface-roots-v1。当前插件阶段的真实验证状态以 feature_list.json 与 session-handoff.md 为准。

## 最新美术与产品计划

影视级美术目标未完成。2026-10-01 已实际审看 Crazy Ivy 商品图库/视频及全部8条文字评价、5条关联讨论回复；完整路线见 [产品计划](docs/LIVING-VINES-PRODUCT-PLAN.md)，评论来源见 [Fab 反馈](docs/references/crazy-ivy/FAB-FEEDBACK.md)。UE5.8.3真实基线、M0固定对照/受限原型和 [M1自然无叶骨架](docs/NATURAL-SKELETON.md) 已分阶段验证；新无叶图为 `/LivingVines/Examples/CinematicStudy/LV_NaturalSkeleton`，[M2立体叶簇与微距发育](docs/IVY-FOLIAGE.md) 已完成22真RHI测试、独立宿主与Cook阶段验证；新图为 `/LivingVines/Examples/CinematicStudy/LV_IvyFoliage`。**用户审看后撤回M2美术通过，feat-025重新in-progress，M3暂缓**；技术通过不代表整株效果成立。下一步按 [美术重设计](docs/IVY-ART-REDESIGN.md) 先解决覆盖形态、真实枝叶团与默认资源。保留0.6.0及旧图；素材文件整理最后处理。

## 新工作流

2026-10-02 新增 [接触与叶群返工](docs/IVY-CONTACT-REWORK.md)：`/Game/Diagnostics/CrazyIvy/LV_ContactIvy` 为原参考支撑对照，`LV_ContactNeutral` 为中性石墙。默认关闭的 `ContactCanopy` 区分贴附轴、承叶侧枝与探索枝，取消新模式按深度整体抬高，加入重力/再接触、转角半径检查和次级承叶枝。实际正面、侧面、无叶图见 [返工审图](docs/evidence/ivy-contact/visual-review.md)。**技术返工不等于影视级美术通过，M2 仍在进行。**

隔离诊断后新增 [多枝梢贴附生长](docs/IVY-EXPLORING-STUDY.md)，开关默认关闭，旧配方保留。原参考场景样段 `/Game/Diagnostics/CrazyIvy/LV_ExploringIvy`；26 真 RHI 测试、32 运行检查和冷重开静态对照通过。当前只完成第三步的第一版，仍缺少自由垂挂/再接触及最终美术效果，不作为 M2 完成。

2026-10-02 的 [资产/场景隔离诊断](docs/IVY-ASSET-ISOLATION.md) 已迁移 Crazy Ivy 原始叶片与清理后的示例关卡，替换为 LivingVines。实图发现并修复导入支撑法线反向，新增局部细分，25 项真实 RHI 测试通过；影视级目标仍未达标。当前诊断图 `/Game/Diagnostics/CrazyIvy/LV_CrazyIvyLivingVinesAdaptive`，原版本与失败证据均保留。

2026-10-02 的 [攀升与叶面迭代](docs/IVY-CLIMBING-STUDY.md) 新增 `LV_ClimbingCanopy`、`LV_ClimbingSupports` 和 `LV_ClimbingLeafStudy`：侧枝攀升、梢端疏叶、同根叶中心间距、V2曲面叶及图集碎片修复。实机检查与冷烘焙通过，美术仍未达标。接下来按用户要求迁移Crazy Ivy资产做同条件隔离对照，再决定场景迁移与算法返工。

2026-10-02 的 [枝叶关系返工](docs/IVY-LEAF-STUDY.md) 新增 `LV_LeafStudy` 小枝对照和 `LV_OrganizedCanopy` 整株对照：按枝条组织叶型、大小、姿态与颜色，梢端使用幼叶，枝干增加显示曲线细分。23 真 RHI 测试、实际交互与冷重开烘焙对照通过；美术仍未验收。

M2 叶冠返工已有独立实机样段：[使用与边界](docs/IVY-CANOPY.md)、[当前整株/侧面/石墙图及生长视频](docs/evidence/ivy-canopy/visual-review.md)。新地图为 `LV_IvyCanopy`、`LV_IvyCourtyard` 和四支撑对照 `LV_CanopySupports`；近墙短枝已接入三维清除、恢复与重演，六叶形池参与实际PCG和静态烘焙。**仍未完成 M2 美术验收**，旧场景保留。

通用静态支撑/代理、美术预设与空间引导、默认立体枝叶、静态烘焙及保存的 Sequencer 重演均进入独立插件工作流。入口 [插件使用文档](Plugins/LivingVines/README.md)、[支撑输入](docs/SUPPORT-MESH.md)、[美术引导](docs/ART-DIRECTION.md)、[植物品质](docs/PLANT-QUALITY.md)、[静态烘焙](docs/STATIC-BAKE.md)、[时间线](docs/TIMELINE.md)。阶段状态与实际验证以 feature_list.json 为准。

## 运行

双击 run-surface.cmd 构建并打开曲面场景（SurfaceGarden）；run-understory.cmd 构建并打开新版林下场景（1920×1080，三组摄影机）；run-garden.cmd 会先构建再打开实体藤蔓；run-demo.cmd 打开原平面实验。编辑器默认打开 /Game/Maps/VineGarden，按 Play 开始。维护入口是 init.cmd。Node 不在 PATH 时，入口会寻找已安装的 bundled runtime；本机路径见 docs/ENVIRONMENT.md。

    node scripts/ue.mjs build
    node scripts/ue.mjs launch -game -windowed -ResX=1600 -ResY=1000

打开编辑器：node scripts/ue.mjs launch /Game/Maps/VineGarden，然后 Play。原实验保存在 /Game/Maps/Mycelium。四套地图均包含材质、相机和可运行对象。新版地图为 /Game/Maps/Understory；原版本标签 vine-garden-v1 指向 4c85743。

本机的旧 VC++ runtime 预检问题已在插件打包阶段处理，升级至 UE 随附的14.50.35719，安装器建议重启但未自动重启；详情及失败历史见 docs/ENVIRONMENT.md。

## 交互

- 1 / 2 / 3：生长、自动抑制恢复、障碍三组实验。
- 藤蔓场景左键：追加根系，保留已有植物和模拟时间，默认上限 5，可在运行时 LIMIT 中修改为 1–32；R 可重新开始。
- 平面场景左键：增加种子并重启生长时间，最多 32 个种子。
- 右键按住或拖动：清除鼠标局部藤蔓；B 切换 AUTO RECOVER（默认）/ KEEP CLEARED，当前模式显示在 HUD。
- AUTO RECOVER：松开后自动生长，每次笔划有不同的局部延迟和恢复速度，随机参数不会逐帧闪变。
- KEEP CLEARED：松开后持续空白；左键在空区种植，只解锁该连通空区并从点击处逐渐生长，其他独立空区保留。切回 AUTO 会释放全部保持清除区。
- 右上角 ROOTS 显示当前占用，LIMIT 输入框可输入 1–32，回车立即生效。实体场景默认 5；降低上限保留现存植物，只限制新增。
- KEEP CLEARED 擦到根部释放名额，擦掉枝叶不会删除仍存活的根系；下一次 plant 回收已清除的旧根系，可反复清除再种。R 重置根系与清除记录，保留 B 模式及输入上限。暂停时右键不改变清除记录。
- 清除针对模拟藤蔓和叶片；蕨类、蘑菇、苔藓等外围布景仍是静态美术资产。
- 方向键：移动抑制代理；A 开关代理。
- Space 暂停，R 重置当前实验。
- SYLVA / ASCENT：C 切换全景 / 墙面近景 / 树干近景；可直接在墙面、树干和墙脚种植、清除。V 切换 128×96 / 96×64 曲面网格。
- UNDERSTORY：C 切换全景 / 微距 / 俯视镜头，H 隐藏或恢复界面；3 自动切到障碍总览。
- D：最终画面、种子 ID、欧氏距离、梯度、障碍/可达性、覆盖量、精确距离误差、中间轮次。
- J：选择 JFA 中间轮次 0–8；V：原三图 192×128 / 96×64，曲面图 128×96 / 96×64 状态网格切换并重置。
- F9：保存当前画面至 Saved/JFA。时间、种子数与视图显示在 HUD。

## 复现与验证

    node scripts/ue.mjs surface-capture
    node scripts/ue.mjs surface-input
    node scripts/ue.mjs root-input
    node scripts/ue.mjs surface-reopen
    node scripts/ue.mjs cinema-capture
    node scripts/ue.mjs cinema-input
    node scripts/ue.mjs cinema-reopen
    node scripts/ue.mjs art-capture
    node scripts/ue.mjs art-input
    node scripts/ue.mjs art-reopen
    node scripts/ue.mjs doctor
    node scripts/ue.mjs test
    node scripts/ue.mjs capture
    node scripts/ue.mjs input-audit
    node scripts/ue.mjs reopen
    node scripts/verify.mjs

capture 从保存地图分别重开三个 UE 进程，以 60 Hz 固定步长拍摄真实 D3D12 帧，输出 Saved/JFA/scenario-{1,2,3}-{0,1,2}.png。不是 CPU 生成图片。create-level 可重新生成本项目的地图展示对象和材质；通常无需执行。

## 文档

- [Crazy Ivy 与 LivingVines 产品比较](docs/CRAZY-IVY-COMPARISON.md)：独立 UE5.8.2 工程实测、Fab 差距及后续通用支撑面/美术工作流优先级。

- [效果优先开发路线](docs/DEVELOPMENT-ROADMAP.md)：规划整理、技术可行性、实施顺序与后续工具化。
- [曲面阶段合同](docs/SURFACE-GROWTH.md)：曲面拓扑、交互、美术及验收范围。新场景图像见 [曲面视觉审查](docs/evidence/surface-visual-review.md)。

- docs/PRODUCT.md：范围与行为合同。
- docs/ALGORITHM-CONTRACT.md：oracle、tie、sentinel 与先验误差预算。
- docs/RESEARCH.md：算法、图形资源与实现限制。
- docs/evidence：真实测试、回读 CSV、视觉与性能记录。
- docs/VERIFICATION.md：失败关闭的验证门槛。
- docs/REFERENCES.md：只读参考项目与来源。
- AGENTS.md / progress.md / session-handoff.md：后续维护入口。

资产均从 A32 选择性复制，原版及新增资产来源与 SHA256 分别见 docs/evidence/art-assets-manifest.json、cinematic-assets-manifest.json。A32 和 UE 引擎保持只读。默认只做本地 Git 提交。

实体场景范围：前三图保留地面版本；SurfaceGarden 增加参数化折转墙面与倾斜树干；PCG 负责叶片装配，连续主干由 C++ 生成。交织高度采用几何避让，并非完整植物物理模拟。障碍几何来自同一模拟网格；封闭区不会凭空生长。装饰性外围石头不属于模拟障碍。运行时根系上限为 1–32，状态纹理为 8192×8，每根最多 2048 个节点。增大上限会增加生成和绘制成本。

UNDERSTORY 在独立材质和地图中增加扫描蕨类、苔藓、倒木、菌菇、双股交织主干、浅景深、Lumen 间接光及运行时虚拟阴影。离开该场景会恢复原阴影开关。摄影机表现仍是可交互实时渲染，不是离线路径追踪电影成片；外围生态布景与孢子属于装饰，GPU 状态只驱动活动藤蔓和叶片。详见 docs/CINEMATIC-DIRECTION.md。
