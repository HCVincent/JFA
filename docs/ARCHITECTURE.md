# 实现架构与关键不变量

本文件保留实现合同与决策历史。当前实现细节、复杂度与限制见 RESEARCH.md；实际证据见 docs/evidence。

## 分层
- JFA 项目/演示层：输入、相机、障碍、种子和参数；保持可录制的确定性场景。
- 核心算法：小尺寸 CPU 精确最近种子参考；边界条件、种子有效性和重复 ID 的合同。
- GPU/RDG：种子初始化 → 多轮 Jump Flood Ping-Pong → 距离/ID/梯度 → 有障碍约束的状态更新 → 材质读取。
- 表现层：菌丝细节、边界脉冲与颜色层次；Niagara 粒子为可选增强，不替代核心模拟。

## 距离与传播分开
JFA 计算近似 Euclidean nearest-seed distance；不是 geodesic distance，也不天然是 signed distance。
Signed distance 若需要，明确 inside/outside 的分类方法和符号约定。
菌毯绕障碍需要局部可达传播、受约束的 arrival-time 求解或其他明确算法。局部 stencil 必须阻止对角穿角；JFA 可以提供障碍距离、边界外观和引导数据，但不能跨墙直接播种。
生长与退缩保存跨帧状态，时间步与物理/效果单位明确；调节帧率不能随意改变速度。

## UE/GPU 不变量
- 所有核心迭代均有清楚的 read/write 分离；禁止同一轮邻域计算无序就地写。
- 持久纹理与当前 RDG 图的资源寿命区分；不保存跨帧 FRDGTextureRef/FRDGBufferRef。
- GameThread 参数以快照交给 RenderThread；处理世界销毁、PIE 重开、分辨率变化和资源重建。
- 每个模拟步只执行一次，不能因多个 view/scene capture 重复生长；模拟拥有者与视图解耦或有明确去重。
- 默认边界 clamp/无通量，禁止无意 wrap；无种子输出有效 sentinel，不产生 NaN/假近邻。
- 先验证 32 位精度，再研究低精度；相等距离时 ID tie-break 一致，误差测试以距离正确性为主。
- 不在日常渲染路径逐帧阻塞 GPU 回读；测试/统计使用受控 readback，报告其成本。
- 不修改 Engine 安装。使用项目模块/插件可支持的接口，把绑定与渲染顺序记录清楚。

## 已实现的具体资源路径
MyceliumDemo 接收输入并按固定 60 Hz 提交快照。MyceliumRender 在 RenderThread 构建 RDG：JFAGPU 最近场、JFAGrowth 障碍到达场与覆盖量，Display.usf 输出 RGBA16F 展示纹理。六个 pooled buffer 通过 extraction 保持跨帧状态；EndPlay 等待排队命令再释放。日常路径只非阻塞轮询 timestamp，缓冲区回读仅出现在 Automation 与显式 input-audit。

JFAScene 的 BFS 只计算安全的 GPU 迭代上界。Dijkstra 和穷举最近场是独立参考，不替代核心 GPU 到达场与 JFA。误差视图明确使用 CPU exact debug 数据。

## 决策记录
2026-09-21：新建 UE 5.8 工程；5.3 教程只读参考。理由：避免把迁移工作和自己的算法混为一体。
2026-09-21：平面菌毯作为第一个交付物。理由：可达性与 GPU 状态可单独验证，避免任意曲面参数化抢走研究重点。
2026-09-21：JFA 与生长求解解耦。理由：近似欧氏距离不能证明绕障碍传播正确。

## Entity vine extension

VineGarden generates tapered tube geometry with a per-ring attachment index in UV1. PCG consumes leaf transforms and packs StateIndex into per-instance custom data using a real Static Mesh Spawner. Vines.ConnectedState runs in the existing RDG graph and writes an 8192×8 RGBA16F atlas (65,536 nodes; at most 2,048 per root × 32 roots), restricting each node by coverage and birth time along its ancestry. The material uses this for masks and attached radial/petiole growth. Rebuilds preserve each existing seed subsequence; late seeds carry a tick offset into the GPU arrival initialization. Guide strands use CPU clearance-aware routing for geometry only; the GPU constrained arrival and state solver remains authoritative. Garden picking uses the current viewport projection matrix without integer truncation.

## Persistent removal / organic recovery
MyceliumDemo owns a per-cell float4 edit map (hold flag, earliest regrowth time, rate, reserved). RMB sweeps a capsule from the previous in-bounds cursor position, preventing gaps during fast drags. Pause ignores brush painting. A dirty map snapshot is uploaded once, extracted as an RDG pooled buffer, reused while idle, and rebuilt on grid reset. GrowthCS smoothly retires held/delayed cells; released cells have a local growth ramp and rate. The edit map can only reduce the original arrival-governed growth target; it cannot make unreachable cells grow.

A stroke samples one FRandomStream seed; a bilinearly interpolated smooth hash at a four-cell scale supplies stable local variation. Automatic release delays are 0.05–0.45 s after the last brush visit; rates are 2.6–4.8 per second. Interactive sessions choose a fresh seed; -JFARecoverySeed=N overrides it, with 1729 for audits. No per-frame random sampling or topology teleportation. Replant opens only the clicked four-connected painted component, scheduling cells by cardinal brush-region distance / existing growth speed. This CPU traversal edits permission times only; GPU constrained arrival and connected vine state remain authoritative. Root capacity defaults to five for garden exhibits and is editable at runtime from 1 to 32 with a Slate text box. Lowering it preserves existing roots. Roots whose origin cells are held no longer occupy capacity; they remain available for AUTO recovery until the next successful sow prunes them before unlocking a connected painted region. Seed identities increase monotonically between resets, preventing identity reuse when array entries are removed. Failed planting does not release a region. Appending preserves existing subsequences; pruning can reweave heights, but surviving root identities, birth times and XY paths remain stable.

## Surface extension — foundation
JFASurface introduces explicit weighted graph adjacency independent of atlas layout, local position/normal/tangent frames, a rounded floor/wall and periodic tapered leaning trunk, and nearest ray/triangle picking. Surface.usf uses read/write-separated RDG relaxation, seeded through existing arrival initialization; coverage still uses the fixed-time GPU growth step. Surface graph costs are world-space chord lengths normalized by chart cell scale. CPU double-precision Dijkstra is test-only. This is the discrete surface graph distance, not exact continuous geodesic distance. Geometry/interaction integration is the next feature.

## SurfaceGarden 运行集成（2026-09-26）

AVineGarden.SurfaceGrowth 默认 false，原三图继续既有实现。新图使用 128×96 atlas；FSurfaceAtlas 同时提供支撑网格、最近射线命中与显式度量邻接。MyceliumRender 的 dirty 分支通过 AddSurfaceArrival 执行真实 GPU 加权松弛，覆盖量、恢复与祖先可见性继续复用既有 RDG 管线。

IterationBound 的新重载先构造 BFS 可行路径森林，用最大可行代价减最早种子代价、除最小正边权，求最短路径边数的保守上界，并与 N−1 取小；CPU 不提供最终 arrival。默认三根 135 轮、单根绕障碍 225 轮，代替 12,287 轮。独立 double Dijkstra 只用于自动测试，误差合同不变。

VineSurface.cpp 负责局部法线/切向的连续枝条、分枝与 PCG 叶片；引导路径只定义几何，显示仍受 GPU arrival、根系出生、父子祖先与清除状态限制。显式底部连接使单一地面根系可爬上树干；图集相邻不构成物理连接。每根最多 2,048 节点，状态纹理 8,192×8。

SurfaceEditDistances 用表面邻接计算编辑距离与保持清除区的连通性。右键笔划沿图上的有效路径插值，树干周期接缝连续；左键仅释放点击连通空区，保留根系容量回收及 1–32 输入。它属于编辑权限，不代替 GPU 生长求解。

新 Content/Surface 材质与 SurfaceGarden 地图隔离存储，原 Content 材质/地图不改。create_surface.py 可再生成并等待 PCG 后保存；check_surface.py 只重开检查，不能用再生成冒充持久化。

## LivingVines runtime plugin（feat-016）

核心文件迁移到 Plugins/LivingVines/Source/LivingVinesRuntime，HLSL 位于该插件的 Shaders。PostConfigInit 注册原 /JFA 虚拟着色器路径，算法主体不变。JFA 项目模块保留演示 HUD、相机、输入、资产制作工具与 Automation；CoreRedirects 保持旧四张地图中的 VineGarden / VinePointsSettings 类引用。

ALivingVineField 继承 AVineGarden，独立拥有固定步长时钟、种子、清除恢复图、随机流、RDG 跨帧资源及动态材质纹理。它只接受世界坐标操作，不读取鼠标、不修改全局渲染开关。PCG 输入从局部叶片变换转换到 Actor 世界变换，支撑几何保持局部坐标。EndPlay 清理该 Actor 的 PCG 资源并等待其排队渲染命令完成。

插件包的示例 Blueprint 实际调用 PlantAtWorldPosition / ClearAtWorldPosition。可选 LivingVinesExampleInput Actor 负责拾取和按键，LivingVinesExampleGameMode 不生成默认 Pawn。示例包使用自包含程序化植物材质与 Engine Plane；高精度森林展示资产仍属于原工程。当前支持参数化墙面和树干，不宣称任意网格自动贴附。
