# 验证合同

## 入口与阶段
- init.cmd 或 node scripts/verify.mjs --harness：检查 harness 文件、JSON、依赖 DAG、WIP、证据引用与脚本语法。不编译产品，不能算产品通过。
- node scripts/ue.mjs doctor：读取 UE 版本，检查 Editor/UBT/.NET，运行 UBT ValidatePlatforms Win64。
- node scripts/ue.mjs build：使用 UE 自带 .NET 运行 UBT，编译 JFAEditor Win64 Development。
- node scripts/ue.mjs test：运行 JFA.* 自动测试并读取新建的 Automation index.json；无测试、缺报告、任何失败/未运行都失败。真实 D3D12 RHI，不加 NullRHI。
- node scripts/verify.mjs：harness → build → test → live input-audit → saved-asset reopen → curated acceptance evidence。项目尚未生成时明确失败。

需要单组调试时：node scripts/ue.mjs test --filter JFA.CPU。完整 test 必须含 JFA.CPU、JFA.GPU、JFA.Growth，每组至少一个实际测试。已验收地面阶段共七个 Automation 测试，完整 gate 包含 118 条集成交互断言；独立容量套件见 capacity-full-verification.json。模拟输入与真实 Windows 键盘检查的区别见 evidence/demo-validation.md。

## 算法验收
CPU 参考：直接枚举种子计算 squared distance；无种子、单种子、重复种子、边角种子、等距 tie、非二次幂与窄尺寸都有断言。
GPU：实际 dispatch / readback，至少 32x32、64x64 与非二次幂尺寸；对照独立 CPU exact oracle。给出 max/RMS distance error、错误位置和最坏案例；tie 不应被误判成距离错误。
JFA 是近似算法，不要求所有任意输入严格等于 exact。实现前在测试中确定针对固定语料的误差预算并解释，不能见到失败后悄悄放宽。精确特例必须满足精确解；近似随机用例必须报告误差，不仅检查有限数。
增加一步修正的版本必须与标准版本对照；算法贡献可以是实现/测量，不声称首创。

## 生长/交互验收
固定种子、固定模拟步；自动断言有效区内 growth 增长、抑制后减少、重置恢复，障碍占据为零（允许预先明确的浮点容差）。
封闭环不能漏入；有限墙绕端部；窄缺口能通过而实体墙不能通过；对角接触不能穿角。取至少三个时刻，检查远侧新生长与可达传播有关，不是全屏独立噪声出现。
比较不同渲染帧率但相同模拟时间；检查暂停/重开 PIE/分辨率切换无旧数据和崩溃。

## 视觉与性能验收
实际启动 UE / PIE 或 standalone -game，操作播种、抑制、暂停、重置、调试视图。保存关卡后重开再次验证。
截图必须来自本项目真实帧；程序生成概念图、材质预览、CPU 模拟图不能代替 UE 最终画面。
审看 growth / retreat / obstacle 的三段证据：轮廓有机、分枝层次、边缘与成熟区可辨、Bloom 不淹没细节、障碍绕行可读、画面无黑屏/棋盘材质/明显闪烁。审看结论写入 docs/evidence/visual-review.md，指出缺陷与修复，而非只写“好看”。
记录 GPU/驱动、分辨率、场大小、种子数、step 数、pass 耗时、显存和观察方法。时间戳不可用时说明并继续获取有效 profiling，不伪造数据。

## 最终证据清单
完成产品前创建 docs/evidence/acceptance.json，格式：
- sourceFingerprint：node scripts/verify.mjs --fingerprint 当前输出（包含 Source/Plugins/Config/Content/Build 与 uproject）
- engineVersion：本次运行 UE 的版本字符串，须为 5.8.x
- scenarios：growth、retreat、obstacle 三项，每项 status=passed、steps（实际复现操作）、artifacts（相对仓库的真实截图/视频路径）
- visualReview：docs/evidence/visual-review.md
- gpuValidation：docs/evidence/gpu-validation.md（含原始数据路径和误差结论）
- performance：docs/evidence/performance.md（实际硬件与测量表）
- reopenVerification：docs/evidence/reopen.md（重开步骤、时间及结果）
脚本检查上述证据存在、范围及源码签名。机器检查不能替代对截图的真实审看，也不能证明报告陈述真实；实现者必须完成实际观察。
原始日志留在 .harness/runs 或 Saved；最终支撑结论的小型 JSON/CSV/截图复制到 docs/evidence 并提交。不要把整个 DDC 或测试临时目录提交。

## 提交与回归
每个 feature 的 evidence 数组记录 kind、path、summary；done 必须覆盖 requiredEvidence。若失败保持 in-progress/blocked。修改相关实现后重新生成证据；发现回归可重开 feature 并写明原因。
最终验收后提交；git status --short 应为空。不存在“只做文档/只编译就完成菌毯”的捷径。

## Entity garden commands

- art-assets validates selected migrated assets on actual UE.
- art-create recreates project-owned materials and scene, waits for PCG completion and saves; source A32 is untouched.
- art-capture records three scenarios and requires a successful GPU far-side passage assertion in scene 3.
- art-input checks 28 assertions through UE input and actual GPU texture readback.
- art-reopen verifies saved geometry, PCG instances/materials and camera without regeneration.
- Full verify now runs both input/reopen suites and validates both source-fingerprinted acceptance manifests.

## UNDERSTORY 影视美术扩展

- node scripts/ue.mjs cinema-create：生成独立地图与材质，等待真实 PCG 输出后保存；材质编译或 Python 错误会失败。
- node scripts/ue.mjs cinema-assets：真实 UE 加载新增扫描资产。
- node scripts/ue.mjs cinema-capture：分别启动三个 D3D12 进程，1920×1080 捕获生长、抑制恢复、障碍，总共九张图片。cinema-capture 1 1 额外捕获微距镜头。
- node scripts/ue.mjs cinema-input：在运行地图上注入真实控制器输入，检查 GPU 状态及三次镜头切换、HUD 隐藏恢复。
- node scripts/ue.mjs cinema-reopen：重开保存地图，确认 PCG、几何、材质、三台镜头、Lumen，以及扫描叶片 ART.R 透明度接线。
- 完整 verify 仍执行原版和实体藤蔓的输入与重开，同时加入新场景验收 manifest；三个 manifest 均必须匹配当前产品指纹。

性能区分：cinema-gpu-N.csv 是核心 RDG 图时戳，cinema-frames-N.csv 是 RHIGetGPUFrameCycles 得到的整帧 GPU 时间与实际 Tick DeltaSeconds。固定 60 Hz 指模拟取样时间，不能把它当作实机 60 FPS。统计排除前 120 帧预热及无效 0 值，保留截图期间的其余样本。

## Persistent removal / organic recovery
- node scripts/ue.mjs recovery-input [planar|garden]: defaults to Understory, real D3D12 controller inputs and GPU readback, fixed random seed 1729, 3070 simulation frames. Validates prolonged hold after release, two separate cleared islands, replant birth/outward timing, isolated unlock, organic variation across strokes and space, return to auto, reset, pause and root-cap feedback. Saves recovery-audit.txt and ten actual rendered frames, including eight-root and 32-root capacity checks.
- Full verify includes recovery-input in addition to all prior tests/input/reopen checks. Capture scripts remain fixed-seed reproducible demonstrations; manual recovery randomness is exercised by recovery-input.

### Root capacity regression
`node scripts/ue.mjs recovery-input` includes fill → persistent erase → replant twice in study 3, lowered-cap preservation, numeric validation, Slate Enter commit, planting eight roots and real GPU state above index 8192. Runtime LIMIT accepts 1–32; clear through a root origin to release its slot. Partial branch erasure retains its living root.

## SurfaceGarden 曲面阶段

- surface-create：生成新图及两个独立支撑材质；等待 PCG 后保存。
- surface-capture：主镜头三段各三帧，生长 1/4/12 秒、退缩 4.9/7.9/13 秒、绕障碍 1/7/18 秒；真实 D3D12，输出 1920×1080。surface-capture 1 1 / 1 2 拍摄墙/树近景（同时覆盖 Saved 中的场景 1 临时文件，归档主镜头后再执行）。
- surface-input：26 条控制器/实际 GPU/几何断言；墙和树直接命中、上限、两轮回收再种、周期接缝、图集隔离、祖先连通和单根跨接触生长；2670 帧后必须输出 MYCELIUM_SURFACE_COMPLETE PASS。
- surface-reopen：新进程载入已保存地图，检查支撑/藤蔓几何、PCG、材质、三台摄影机、Lumen 与布景对象，不重建后再保存。
- JFA.Surface 测试包含独立 double Dijkstra 对照；运行尺寸 128×96 纳入真实 GPU 回读，误差阈值仍 0.002。完整 JFA.* 现为九项。
- 完整 verify 增加 surface-input、surface-reopen 和第四份 surface-acceptance.json；原版所有 gate 保留。仅当前源码指纹的真实证据可更新 manifests。

整帧表面性能来自 surface-frames-N.csv（RHIGetGPUFrameCycles）；核心来自 surface-gpu-N.csv。这两个成本不能相互替代。性能结论的范围、采样过滤与预设根数见 evidence/surface-performance.md。

## 孤立曲面萌发点回归

node scripts/ue.mjs root-input 分别启动墙面和树干两个真实 D3D12 进程，清除初始植株后通过实际屏幕拾取与模拟左键创建孤立植株。每株验证唯一无父节点、根尖半径 <0.25 cm、离支撑面间隙 <0.08 cm、首个侧枝距起点 >25 cm、分枝节点最多两个子节点及出生时间/真实 GPU 祖先关系。输出 root-{1,2}-{young,developing,mature,side}.png 和 root-{1,2}-input.txt。每次先删除对应旧截图，缺图、断言失败或非零退出均失败。

完整 verify 已包含 root-input；视觉审查必须包含孤立点击与侧面根部，不能用满屏成熟叶片替代。surface-refresh 仅刷新保存地图中的植物预览并保存，保留布景、灯光、相机与材质；surface-reopen 保持纯检查。

## 独立插件验证

依次执行 node scripts/plugin.mjs 的 assets、audit、build-plugin、prepare-host、host-build、reopen、host-audit、package-host、package-audit、verify 子命令。assets 需要先构建 JFAEditor。生成文件与宿主工程放在 .harness，记录见 .harness/plugin-state.json；产品文件仅位于 Plugins/LivingVines。

audit 实际运行保存的 Blueprint 图表，读取 D3D12 RGBA16F 状态，核对不同位置/旋转/缩放区域的 PCG 实例，验证清除释放名额、再次种植、暂停隔离与销毁邻区后的资源独立性。fresh host 不含原 JFA 模块和 /Game 美术资产；reopen 检查插件资产依赖。package-audit 必须运行 BuildCookRun 产生的 Development 可执行程序。verify 要求每项真实退出码、至少 29 条运行断言和相同产品源码指纹；不能以编辑器编译代替打包运行。完整 verify.mjs 同时保留原四图所有回归门槛。

C++消费者若直接包含公开的VineGarden/LivingVineField头，Build.cs除了LivingVinesRuntime还应直接声明PCG依赖，避免PCG公共头模板实例化的链接符号缺失；纯蓝图使用不需要写Build.cs。独立验收宿主明确声明该依赖。

## 通用支撑、默认植物、烘焙和时间线

完整验收新增 support.mjs、art-direction.mjs、plant-quality.mjs、static-bake.mjs 和 timeline.mjs 的 verify gate，均保留原四图输入、重开和图像门槛。当前 JFA.* 已有17项实际D3D12 Automation（九个必需组），新增保存记录/标准LevelSequence持久性与非法输入检查，原测试不移除。

timeline.mjs create生成实际记录；assets生成保存的示例地图/原生Float轨道；reopen与host-reopen检查资产与编辑器GPU跳转；audit、host-audit、package-audit分别真实运行原工程、独立宿主和Cook可执行程序，至少62检查，完整GPU状态、节点/身份/叶片实例零差异，以及8对真实帧固定MAE门槛。捕获输入指纹和保存资产SHA256防止沿用已改变的记录；冷载入必须使用保存的LevelSequence而非只新建瞬态轨道。

重新生成自建示例资产时先保留可恢复副本；不覆盖用户资产。产品源冻结后运行所有整合/回归，再更新四份当前指纹manifest和feature状态，完整node scripts/verify.mjs必须实际输出PASS。GPU出生/展开CSV、原始命令、真实退出码、截图、性能样本和失败历史随阶段证据归档。

## M2 接触与体积返工

按 [返工合同](IVY-CONTACT-REWORK.md) 验证职责、连续离面长度、重力和再接触。同镜头正面/侧面有叶和无叶骨架必须成组归档。旧最大离面距离断言仅是旧模式回归，不能作为新模式美术接受依据。
