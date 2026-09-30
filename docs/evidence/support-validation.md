# 通用静态支撑面验证（阶段 017）

UE 5.8.2 / CL 56702186，Windows，D3D12 SM6，RTX 4060 Ti 16 GB。当前产品指纹 8417d713e3f982ce63f53d2b75da1c08e5a499b925179ae9016a828f9d9794d7。

## 已执行通过

- 当前 Editor build：.harness/runs/2026-09-30T12-29-52-333Z-build-6cb93481，exit 0。
- 当前真实 RHI Automation：11/11（原 9 项 + JFA.Support.TopologyAndAsset / MetricArrivalGPU）；原始导出 support/automation-tests.json。
- 普通 Static Mesh 烘焙曲墙 5828 节点、锥形树干 8688 节点、UE Cube 1920 节点。资产和示例保存，冷重开不需要重建源工程。
- 原项目、全新宿主、Development 打包程序各 33 项真实 GPU/PCG 断言。包含蓝图入口、贴面叶片、单根及完整祖先、变换、keep-cleared、容量回收、渐进重植、恢复、暂停、重置和销毁另一区域。三份 audit.txt 和实际图片保存于 support/。
- 原插件示例三处各 29 项断言；BuildPlugin Editor / Development / Shipping 构建 exit 0。Shipping 仅证明编译；实际启动验收为 Development。
- 空白宿主冷重开后还能调用 Editor-only Baker，生成 /Game/SupportAuthoring 的 Cube 数据资产。Runtime 模块没有 MeshDescription / UnrealEd / AssetRegistry 依赖；打包程序实际读取序列化拓扑。
- BuildCookRun build/cook/stage/archive 均 exit 0；两张插件示例地图实际运行成功。完整命令、退出码和日志路径见 support/installation.json。

## GPU 对照

独立双精度 Dijkstra 与 HLSL/RDG 回读比较：折面 + 相邻 0.02 cm 的断开壳层 max error 0.000008106；延后出生 0.000116944；无种子 0；封闭折面 0.000002831。均低于固定预算 0.002，断开及障碍处覆盖为零，覆盖值有限且在 [0,1]。表面编辑权限也沿同一显式图隔离。原始记录 support/gpu-oracle.csv。

## 修复与保留的失败

首次 Editor shared-PCH 编译停顿已中止，只终止本任务 UBT/编译子进程；改用项目既有 private-PCH。另修复 C++ 数值转换、Editor PCG 链接依赖、材质 Domain include。脚本修复空包误判已有资产、组件属性访问、项目名 API。失败和中断运行原样保留在 .harness/runs，未计为通过；11 项测试和最终三处运行均在修复后实际执行。

## 阶段边界

本阶段证明静态支撑输入工作流与交互，不宣称默认枝叶达到影视近景品质。方向/密度引导、禁入区、默认枝叶、静态烘焙和时间制作仍是后续 feat-018..021。全产品目标仍 active。原四图重新执行158项输入断言（包含14项孤立根部）、四次冷重开、36张标准图与8张根部图；整组 exit0，逐项执行记录见 support/regression.json。独立通用支撑面阶段017已通过；全产品 gate 因018..021未完成继续保持未完成。
