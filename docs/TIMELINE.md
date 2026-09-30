# Sequencer、保存与确定重演

本阶段使用保存的 ULivingVineTimeline 数据资产和标准 LevelSequence Float 属性轨道。植物的绝对模拟时间由 SequenceTime 驱动，录制、前跳、倒退与乱序跳转使用同一 60 Hz GPU 模拟路径。

双击仓库的 run-timeline.cmd 会先编译再打开时间线示例编辑器。

## 打开示例

1. Content Browser 启用 Show Plugin Content，打开 /LivingVines/Examples/LV_TimelineStudy。
2. 打开 /LivingVines/Examples/Sequences/LS_GardenTake。Sequencer 中已有 Field 的 SequenceTime 轨道，两个线性键为 0 秒和 18 秒。
3. 播放或拖动时间：幼株生长、局部清除、随机恢复、全清除、重新种植来自 /LivingVines/Art/Timelines/DA_GardenTake 的 10 个事件。
4. 倒退时重置 GPU 到初始状态，再逐 tick 重演；不会保留未来覆盖量。序列使用绝对模拟秒数，暂停与 GrowthSpeed 不会暗中改变保存轨迹。
5. 时间定位后暂停，等 PCG 完成，选择场景中的 Bake current Sequencer pose，指定新路径并 Bake。保存的普通 Static Mesh 固定当前展开姿态和风相位。

## 记录自己的轨迹

编辑器放置 LivingVinesTimelineTool，SourceField 选择有 PlantDevelopment、SupportData 和有效美术配置的 Field。StartRecording 从 InitialPlantLocations、时间零开始；开启实时视口以推进模拟。需要交互编辑事件时可在编辑器游戏运行中用蓝图 BeginRecording、PlantAtWorldPosition、ClearAtWorldPosition、SetRecoveryMode、SetRootLimit。

EndRecording 暂停并返回瞬态记录。编辑器蓝图函数 LivingVinesTimelineAssets.SaveRecording 选择新的资产路径；工具 FinishAndSave 包装同一步骤。旧路径不覆盖，保存失败后修改路径可重试同一记录。运行中形态重新应用/Reset 被拒绝；需要换预设时结束录制再重新开始。

记录保存支撑和美术资源引用、Transform、种子、根系初始位置、复制的预设、解析后的引导、展开/风动参数，以及按 tick 排序的操作。Clear 笔划边界保留随机序列推进，因此恢复不会变成每次不同的画面。每条轨迹最多 600 模拟秒和 4096 个事件；时长到顶暂停，事件溢出则明确标记无效并拒绝保存。

## 蓝图重演

SetTimeline(Asset) 后调用 SeekTimeline(Seconds) 或 SetSequenceTime(Seconds)。后者由 UE 标准属性轨道的 Setter 自动调用。添加新的 Sequencer 轨道时绑定 Field，选择 SequenceTime；键值为模拟秒数，不是生长比例。

播放期间拒绝未录制种植、清除、恢复模式、上限和形态修改。SetTimeline(None) 再 SetPaused(false) 可回到交互。SeekTimeline 失败返回 false，TimelineError 显示原因；负数和非有限时间不会改变已验证 GPU 状态。大跨度倒退需要重新计算，目前没有时间检查点加速。

## 保存与平台范围

保存 uasset 属于 LivingVinesEditor 模块；Cook 后的数据和标准 LevelSequence 由 Runtime 模块在独立游戏中重演，不需要源场域对象或编辑器模块。当前不提供网络复制和打包游戏的 SaveGame/任意磁盘保存。存档中的资源仍需随插件/工程 Cook。

## 验收合同

真实 D3D12 读取完整 65,536 像素 RGBA16f atlas：覆盖、生存、萌发年龄和展开进度在录制/重演对应时刻最大误差必须为 0；节点、稳定身份、叶片选择和局部实例 Transform 必须完全一致。以 Tick(1/30)、Tick(1/120) 帧步长和4倍速度记录到同一模拟时刻也需满足此标准；这是帧步长独立性对照，不是实测渲染达到120 FPS。

编辑器内在原工程及新宿主加载保存的 LevelSequence，前跳8秒、倒退1.5秒，直接回读65,536个像素与手动绝对时间目标逐分量比较，要求全部有限且最大误差0。再从磁盘加载保存的 LevelSequence 资产，分别前跳到 8 秒和倒退到 1.5 秒，验证实际 GPU 时间和状态；原工程、全新宿主和独立 Development 包都执行。图像对照在首次对照前固定阈值：8 对完整 1920×1080 帧 RGB MAE <=1/255。图像门槛只衡量重现，不替代完整 GPU 状态与几何对照；外围材质时序、阴影过滤可有局部像素差，不能称全部帧逐像素相同。

执行证据与结论见 [阶段验证](evidence/timeline/validation.md) 和 [图像审查](evidence/timeline/visual-review.md)；feature_list.json 是阶段状态入口。
