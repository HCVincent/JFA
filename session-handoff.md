# LivingVines 0.1.0 — 插件阶段完成

2026-09-29，分支 codex/living-vines-plugin。feat-000..016 全部 done，没有 in-progress；activeFeature=null。迁移前版本 081cf03 由 surface-roots-v1 标签保留。原四张地图及美术 Content 未修改。

## 可用成果

- Plugins/LivingVines：独立 Runtime 模块、C++/HLSL/RDG、PCG 叶片、蓝图 BP_LivingVineField、材质和 LV_Example。
- run-plugin.cmd：编译后直接运行插件示例；也可在 UE 中打开 /LivingVines/Examples/LV_Example，Play 测试。左键种植、右键清除、B 恢复模式、Space 暂停、R 重置。
- .harness/LivingVines-0.1.0-UE5.8-Win64.zip：已生成的 BuildPlugin 分发包，校验值见 docs/evidence/plugin-distribution.json。复制到目标工程 Plugins/LivingVines，启用并显示插件内容。
- .harness/LivingVines-game-1790605028062/Windows/LivingVinesHost.exe：已经实测的独立 Development 游戏。
- Plugins/LivingVines/README.md：安装、蓝图接口、美术替换约定、支持范围。

## 最终验证

node scripts/verify.mjs 于 2026-09-28T14:31:48.217Z 完成，exit 0 / PASS full product verification。9 项真实 D3D12 Automation、158 项交互断言、4 图重开、4 份当前源码指纹清单、插件安装 gate 均通过。主日志 .harness/plugin-full-final.log，结果 .harness/plugin-full-final.result.json，归档 docs/evidence/plugin-full-verification.json。

BuildPlugin 的 Editor Development / Game Development / Shipping 全部通过。全新宿主编辑器编译、5 项资产重开检查及 BuildCookRun Development 通过；原工程、宿主、实际打包程序各 29 项蓝图/GPU 断言通过。Shipping 只验证编译，不声称实测 Shipping 运行。36 张原场景、8 张孤立根部、宿主与打包截图审看完成。

源码指纹：43c3c79b080d3a8d2ba8bf42de4a22e957fd22bc99cef46c07b9cd77d783c3ba。原平面与 VineGarden 的 18 张回归图与前版逐字节一致。完整证据入口 docs/evidence/plugin-validation.md；性能不是 32 根压力测试。

## 范围和下一步

插件 Beta 支持平面与内置墙面/圆柱树干表面，静态平移、旋转、正数均匀缩放、多区域独立模拟。没有任意 Static Mesh 自动贴附、网络同步和存档 API。原影视美术留在原展示工程，插件示例为自包含接入演示。Fab 发布尚未执行。

本阶段没有剩余实现或验收任务，不要重复迁移、重建证据或虚构未完成状态。后续可按用户优先级登记下一功能：通用支撑网格输入，或 roadmap 的方向场 / Space Colonization；一次一个 in-progress。发布前整理素材清单仍为效果完成后的低优先级收尾。当前仅本地提交，不 push。

## 本机与进程

当前阶段的编译、渲染、验收均已退出。不要操作其他工程编辑器；此前观察到 A32 的 UE5.6 编辑器是用户独立会话。

UE 5.8.2 / D3D12 / Win64，RTX4060Ti16GB。VC++ 运行库已用 UE 随附安装器升级至 14.50.35719.0；安装返回 3010（建议重启），未自动重启，随后完整 Cook 与打包实测成功。宿主 Cook 禁用 ZenStore，使用本地存储；不更改原工程此设置。

exec_command 曾因 CET 不可用；备用 Node REPL child_process.execFile。长任务包装器 .harness/run-task.cjs 会保存日志及结果；windowsHide，避免遗留阻塞管道。旧 UHT Category、PCH、PCG 依赖、Python API、ZenStore 和运行库失败均保留历史，最终通过记录单独归档。
