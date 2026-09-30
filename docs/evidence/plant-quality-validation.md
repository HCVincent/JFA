# 默认植物发育验证

UE 5.8.2 CL56702186，Windows D3D12/SM6，RTX 4060 Ti 16GB。当前产品指纹 274f5958a752705de2d5c9dc6140f5c48de14642633a50702b3b2a85917fcf93。

14/14 实际 RHI Automation Tests 通过。新增 BirthAgeAndPoseGPU 用真正 RDG dispatch/readback 检查既有节点年龄、新生、身份复用、退缩、暂停、成熟与节点重排；共享叶片姿态的 CPU/HLSL 对照最大位置误差0.000000564cm，小于既定0.00002cm。原距离场、障碍、支撑和空间引导13项测试保留通过。原始CSV及测试报告在 plant-quality/。

原工程、独立空白宿主、Development打包程序各通过41项实际GPU/蓝图/PCG断言。检查包含根部单一贴面起点、侧枝母枝连续连接、固定种子几何完全复现、两种曲面实体叶片、真实年龄展开、暂停RGBA逐值不变、保持清除释放容量、再种/随机恢复，以及删除早期根系导致节点重排后，存活叶片年龄和成熟姿态继续保留。

原工程和独立宿主冷重开均检查保存的预设/蓝图/地图、PCG实例和全部32个插件包依赖，未引用原工程/Game资源。BuildPlugin Editor、Development、Shipping构建退出0；空白宿主Editor编译及Development BuildCookRun退出0。Shipping仅编译通过，实际运行验收使用Development。构建命令、退出码、日志位置与29步最终管线见 plant-quality/installation.json。

修复过程中保留了真实失败：幼叶成立断言在早于达到0.9存活阈值的帧采样，现保留阈值在成熟帧确认；根节点选择器坐标比较修正；双面世界法线、扫描图集误用、蕨类ART遮罩和尺度修正；跨根节点重排加入身份映射。第一次Cook因额外typed UAV reads拒绝编译，改为独立SRV输入纹理再读取，未关闭检查或降低RHI验证要求。失败日志保留于.harness/quality-*。

旧四图输入、冷重开和实景回归另行记录在本目录 regression.json 与 image-comparison.json。当前阶段不声称静态烘焙和Sequencer可用；这两项按依赖顺序继续实现。
