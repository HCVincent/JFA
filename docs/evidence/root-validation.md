# 根部修复验证记录

2026-09-27；UE 5.8.2，真实 D3D12。源码指纹 8a31379e2a9f9c68f68bf2894984dc3360e2ef1dac7aeaf1086035aa8f1c3289。

## 已执行

- build 第三轮退出 0；前两轮分别为 C++ 窄化/成员遮蔽编译错误、旧游戏进程锁定 DLL，均保留日志。关闭已确认属于本项目的独立游戏后重建通过。
- root-input：墙面与树干共 14 个断言通过。实际屏幕投影拾取及左键事件、唯一根节点、根部半径与间隙、侧枝错位、出生时间顺序、真实 GPU 祖先状态均验证。见 root-1-input.txt、root-2-input.txt。根尖半径均 0.138268 cm、几何间隙均 0.025 cm。
- surface-input：既有 26 个断言通过，保持清除、上限回收、反复重种、树干接缝、上部可达性、封闭区及 GPU 祖先连接。见 rootfix-surface-input.txt。
- surface-refresh：只刷新保存的 SurfaceGarden 植物预览，897 个 PCG 叶片实例；保留场景相机、灯光、外围资产与材质。
- surface-capture 三场景完成，障碍场景 VINE_PASSAGE PASS。
- 原三图全部重新采集；平面与 VineGarden 18 张逐字节一致；Understory 九张重采并审看。详情 root-regression-images.json。

## 未计入成功的运行

Understory 场景 2 首轮退出码 3221225477，启动日志含 MTAccessDetector 数据竞争，堆栈涉及 Core / AutomationWorker / ShaderCompilerCommon 及系统注入模块；不能据此确定根因。失败日志 .harness/runs/2026-09-26T16-58-58-630Z-cinema-capture-2-4722c91f/output.log 保留。重新独立启动场景 2、3 均正常退出 0，采集完成；没有改低断言或忽略非零退出码。

预关闭完整执行已通过 build、9项真实D3D12测试、158条交互断言和四图重开。随后因 cinematic manifest 的截图路径前缀写错而退出1（root-preclose.json）；修正为实际已采集文件后四份当前指纹 manifests 单独验证均通过。最终完整 gate 于 2026-09-26T18:28:32.300Z 正常退出0，日志包含 PASS full product verification。9项真实D3D12自动化测试、158条交互断言（0失败）、四图重开及四份当前指纹清单全部通过。证据 root-full-verification.json；预关闭失败不计为成功。

独立 GPU 曲面 oracle 见 root-surface-gpu-validation.csv；9项自动测试详情 root-tests.json。误差预算保持 0.002，未改阈值。
