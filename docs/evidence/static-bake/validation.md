# 静态烘焙阶段真实验证

指纹 d4375b3e8bfb0e3413d178bd46049c1a3082c48509b83752b5f6312bc9f11e38，UE5.8.2/D3D12。结论通过。

16自动化测试全部Success（15无警告、1既有Baseline警告），包含原距离场/约束Dijkstra/退缩/曲面/支撑/薄引导GPU对照，以及年龄/姿态、65,536节点半精度编码和保存静态网格完整性。报告automation-tests.json及development-gpu.csv/packed-stem-gpu.csv。

36实际整合步骤全部退出0：插件Editor/Development/Shipping构建，空白宿主编译和Development Cook/build/archive；原工程/宿主/打包中品质41、引导33、支撑33及旧插件29断言各通过。原工程和宿主快照29断言各通过，包含不覆盖已加载/未加载文件、空资产拒绝、实际叶片选择和姿态、材质、碰撞及删除源后独立使用；三个静态运行环境各11断言。

14旧场景命令全部退出0，158输入断言、四地图冷重开、44图像审看/量化。安装与完整执行命令见installation.json、regression.json和pipeline.log。此为阶段通过，完整产品gate待feat021。

当前品质帧实测每环境1995核心GPU和779整帧样本；原工程整帧平均7.902ms/p95 8.298ms，宿主4.351/4.730ms，打包4.352/4.739ms。渲染器环境配置不同，不能据此声称跨工程优化。原始样本与范围见timing-summary.json。
