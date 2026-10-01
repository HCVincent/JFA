# 通用静态支撑面：阶段 017

状态：阶段017已完成真实UE5.8.2/D3D12验收。已有 LivingVines 0.1.0 通过标签 living-vines-v0.1.0 保留。

2026-10-02 回归修复：实际导入 Crazy Ivy 支撑后发现绕序与作者法线相反。现在新烘焙以作者法线确定生长外侧，避免正偏移进入模型；并使用共享边一致的局部细分，减少混合尺度模型的无效细分。旧 SupportData 不自动改写，遇到反向贴附请烘焙到新路径再替换。25 项真 RHI 测试和原始三支撑实图见 [诊断](IVY-ASSET-ISOLATION.md)。旧宿主/Cook通过不代表此修复版本已完成打包验证。下文均匀采样描述对应原阶段；新导入烘焙采用局部细分，原最大边长和32,768节点限制保持不变。

## 验收边界

在 UE 5.8.2 编辑器选择一个 Static Mesh（可用简化代理），烘焙成持久 Data Asset，交给 LivingVineField。运行时仅读取烘焙数据，不读编辑器 MeshDescription。支撑面为静态，实例支持平移、旋转、正的均匀缩放。动画骨骼、移动变形、整个场景自动扫描留待后续阶段。

图使用细分三角形中心和共享边中点，度数最多 3。仅共享拓扑边连接，距离近不意味着可达。可显式开启重合顶点焊接以处理导入的 UV/硬法线缝；容差 0.001 cm，非流形和退化输入拒绝。均匀细分保持边界一致，图节点上限 32768；超预算要求降低采样密度或选择简化代理，不截断连接。GPU 仍计算权威到达场和生命周期，CPU 仅提供几何走向和编辑权限。

## 必须通过

编辑器烘焙、资产冷重开、独立 Dijkstra 真 GPU 对照（误差 ≤0.002）、靠近的断开表面隔离、曲面拾取及贴面枝叶、持久清除和容量回收、两个区域互不干扰、独立宿主 Cook/Development 实际运行、原四图完整回归。执行失败记录原样保留，不降低阈值。

## 使用方法

1. 在 Content Browser 启用 Show Plugin Content，打开 /LivingVines/Examples/LV_Support。场景中的曲墙和树干是普通 Static Mesh；旧 /LivingVines/Examples/LV_Example 和原四个 /Game/Maps 场景保留。
2. 放置 LivingVinesSupportAuthoring（编辑器助手），选择 Source Mesh、目标 BP_LivingVineField（或已配置材质和叶片的 Field）、Target Edge Length，以及新的 Asset Path（例如 /Game/Vines/Support_Ruin）。点击 Bake Support。结果和错误显示在 Details 的 Result；已有资产不覆写。
3. 也可直接调用编辑器蓝图函数 LivingVinesSupportBaker.BakeStaticMesh。输出 LivingVineSupportData，放到 Field 的 Support Data 属性。预览使用 Preview Garden。
4. Field 默认显示数据记录的 Source Mesh。Display Mesh 可替换为同一局部坐标下的高精度可视模型，生长仍贴代理；代理必须匹配可视模型表面，本阶段不自动向高精度模型二次投射。Field 负责整体平移、旋转和正均匀缩放，组件局部变换保持一致。
5. 放置可选 LivingVinesExampleInput 后，LMB plant、RMB clear、B recovery、Space pause、R reset 沿用原行为。项目也可直接通过 PlantAtWorldPosition / RaycastSurface / ClearAtWorldPosition 蓝图 API 驱动，不需要示例输入或相机。通用曲面用世界位置或 SupportNodeToWorld，原 SurfacePointToWorld 的 chart/UV 只适用于原参数曲面。

## 输入与性能约束

烘焙读取 LOD0 的 MeshDescription，运行时不读取其 CPU 顶点缓冲。输入须为非退化、具有一致绕序的流形三角面，可有开放边界；可以含断开的表面。共享拓扑边才连通。显式焊接重合顶点采用 0.001 cm 的量化键，处理硬法线/UV 缝，距离相近但不重合的面不焊接。关闭焊接则保持原顶点拓扑；原本分开的重合面也可这样避免连接。

Target Edge Length 是局部厘米；均匀细分保持共享边一致，实际最大三角边不大于请求值。每条曲面边的成本来自实际局部距离，图节点最多 32768（填充图集节点不可种植）。超限会明确拒绝；增大 Edge Length 或用更简单的代理。旧的每株 2048 几何节点、32 株上限和 512 祖先深度预算仍保留。

原始支撑面修改后请重新烘焙到新的资产路径，再替换 Support Data；数据代表烘焙时的拓扑，不在每帧追踪源模型编辑。移动/变形表面、骨骼网格和非均匀 Actor 缩放不在本阶段承诺范围。
