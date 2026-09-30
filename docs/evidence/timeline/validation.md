# 时间线阶段的真实验证

UE5.8.2/D3D12，产品指纹 029654bbc78f0f7693437578b225280189bb56b4d71b36e1cc0678fe15ada325。本阶段整合与回归通过；完整 node scripts/verify.mjs 于2026-09-30T22:10:53.384Z退出0并输出PASS full product verification。命令和原始报告见full-verify.json/full-verify.log。

42个整合步骤全部退出0：原工程构建、17/17真实RHI Automation；BuildPlugin Editor/Development/Shipping；新宿主构建、Cook/build/archive；三个环境各62时间线、41植物品质、33引导、33支撑和29旧插件断言，静态场景各11断言，两次实时快照各29断言。记录资产与两套示例资产以输入指纹及SHA256绑定。原始执行及命令见installation.json、pipeline.log和logs。

每个运行环境九组完整65,536像素RGBA16f GPU状态对照最大误差0；节点、稳定身份、叶片选择及局部Transform完全一致。Tick(1/30)、Tick(1/120)帧步长和4倍速记录到同一模拟时刻也完全一致，不把这些输入节奏当作实测渲染FPS。CSV的node_count和leaf_count为候选几何数量，实际可见数量仍由GPU生命/展开决定。

保存的LevelSequence资产在原工程、新宿主与Cook程序中实际前跳8秒和倒退1.5秒；编辑器原工程/宿主各两次直接回读全部65,536像素，均有限、最大误差0。reopen日志标记LIVING_TIMELINE_EDITOR_SEQUENCE_GPU_PASS，递归33项插件资产依赖，无/Game依赖。

14项旧场景命令完成，158条输入断言、四地图冷重开、44当前图像审看与量化。失败尝试保留：一次林下命令全部交互通过后退出0xc0000005，启动MTAccessDetector及关闭EOSShared报并发错误；相同命令重新执行退出0，未修改测试阈值、关闭检查或修改引擎。根因未确定，不声称已修复UE。失败原始记录位于failures/cinema-eos-*。

初次时间线运行曾56检查通过但退出3，原因是Sequencer在场域销毁后恢复属性触发已释放的渲染状态。新增SimulationEnding和Submit资源有效性保护后，录制、冷重开、宿主、独立程序均正常退出。初次失败保留在failures/initial-shutdown-*，不计为通过。

品质性能每环境1995核心GPU及779整帧样本：原工程平均7.936ms/p95 8.342ms，宿主4.367/4.748ms，打包4.335/4.710ms。渲染器配置不同，这不是跨工程优化结论，也不是时间线4倍速的性能承诺；完整统计和范围见timing-summary.json。
