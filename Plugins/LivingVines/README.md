# Living Vines 0.6.0 · UE 5.8.2

C++ / HLSL / RDG 控制植物生长、退缩和随机恢复；连续程序化枝条与 PCG 叶片实例组成可交互植物。每个 Field 独立维护 GPU 状态。支持静态支撑面/代理输入、美术预设与空间引导、立体枝叶展开、静态烘焙和确定的 Sequencer 重演。

## 安装与示例

将本目录放入 UE 5.8.2 工程的 Plugins/LivingVines；启用 Living Vines、PCG、Procedural Mesh Component，重启编辑器。源码版本需要 Windows C++ 编译环境，预编译包须匹配引擎。当前验证平台为 Win64 / D3D12 / SM6。

Content Browser Settings 勾选 Show Plugin Content，打开下列 Examples：

| 地图 | 用途 |
|---|---|
| LV_Example | 两个独立区域，左键种植、右键清除、B 恢复模式、Space 暂停 |
| LV_Support | 普通 Static Mesh / 简化代理支撑输入 |
| LV_ArtDirection | 预设、方向/密度与禁入区域 |
| LV_BotanicalStudy | 森林、曲墙和树干，两种立体叶片与自然枝干 |
| LV_BakeWorkflow | 编辑器静态烘焙工具 |
| LV_BakedStudy | 只使用普通 Static Mesh Actor 的三个快照 |
| LV_TimelineStudy | 保存的 18 秒交互轨迹、标准 LevelSequence 和当前姿态烘焙工具 |

插件不接管自己的 PlayerController 或相机。示例输入由独立 LivingVinesExampleInput 提供，使用自己的 Enhanced Input 时可移除。

## 静态支撑面与代理

放置 LivingVinesSupportAuthoring，设置 Source Mesh、Target Field、Target Edge Length 和新的 Asset Path，点击 Bake Support。烘焙输出 LivingVineSupportData，指定给 Field.SupportData；已有路径不覆盖。读取编辑器 LOD0 MeshDescription，运行时仅读持久图数据。共享拓扑边决定连通性，靠得近的断开表面不会互通；显式重合顶点焊接可处理硬法线或 UV 接缝。

默认显示烘焙的源网格。DisplayMesh 可替换同一局部坐标下的高精度模型，植物仍贴代理，需自行保证代理贴合可视表面。Field 支持平移、旋转、正均匀缩放；非均匀缩放先烘入源网格。静态支撑暂不追踪骨骼变形、运动表面或整个场景自动扫描。

节点预算 32768；超预算明确拒绝，改用简化代理或增大采样边长。每根最多 2048 个几何节点，祖先链最多 512，每 Field 最多 32 根。

## 美术设置

推荐 BP_LivingVineCinematic，配置 SupportData 和 DA_IvyLush / DA_CordateWrap；也有 Climber、Creeper、Sparse 预设。ArtPreset 控制节间、长度、粗细、方向、枝叶密度、萌发延迟和生长速度。LivingVineGuideVolume.TargetField 指向目标：Direction 改变切平面方向，Density 调节密度，Exclusion 同时限制几何和 GPU 传播；也可用 LocalGuides 数组。

修改后点击 Apply Art Direction。该操作重新开始场域并播种 InitialPlantLocations，运行中的用户根系会清空。记录和重演期间拒绝修改形态。

默认叶片带叶柄、曲面、叶脉、成熟颜色和双面透光，每片 800 三角形。PlantDevelopment 使用实际 GPU 萌发年龄驱动叶片展开；LeafUnfoldSeconds 0.1–30 秒，LeafWindAmplitude 0–0.75 局部厘米。暂停冻结发育和风动。

可替换 LeafMesh / LeafMeshB、StemMaterial、LeafMaterial、WallMaterial、BarkMaterial。动态材质须保留 PlantState 与索引/发育参数；普通静态材质不会自动响应清除。Botanical 枝条 UV1 保存两个 0–255 字节，叶片实例 CustomData[0] 保存节点索引；旧示例枝条保留旧编码。自定义材质应复用对应示例的解码函数。

## 蓝图交互

屏幕坐标 Deproject 为世界射线，传给 Raycast Surface；命中位置传给 Plant At World Position / Clear At World Position。多块区域选择最近命中。通用支撑可用 Support Node To World；Surface Point To World 的 chart/UV 仅用于旧解析支撑。

| 接口 | 行为 |
|---|---|
| Plant At World Position | 添加根；超出表面、重复、暂停或达到上限时返回 false |
| Begin Clear Stroke / Clear At World Position / End Clear Stroke | 连续清除；半径为世界厘米，单次 Clear 也可用 |
| Set Recovery Mode | true 保持清空，false 随机自动恢复 |
| Set Root Limit | 1–32；降低上限保留现有根 |
| Set Growth Speed | 0.05–4；录制将速度折算到模拟时间 |
| Set Paused | 暂停此区域；暂停时种植和清除被拒绝 |
| Reset Simulation | 清空并重置时间/随机序列；录制或重演期间拒绝 |
| Apply Art Direction / Set Art Preset | 应用形态并重新开始；录制或重演期间拒绝 |
| Get Active Root Count / Get Simulation Time | 当前根数和模拟秒数 |
| On Planted | 成功播种的 RootId 事件 |

Keep Cleared 擦掉根释放名额，擦掉叶片保留存活根。再次播种仅释放所命中的连通空区。外围石头、蕨类等布景不属于植物清除。

## 录制、保存和 Sequencer

Begin Recording 从配置的 InitialPlantLocations 和时间零开始，复制预设、支撑/美术引用、解析后的空间引导、Transform、种子和发育参数。只记录实际成功的种植、连续清除、恢复模式和根数上限事件，时间为 60 Hz 固定模拟 tick。

End Recording 暂停场域并返回 ULivingVineTimeline。编辑器中用 LivingVinesTimelineAssets.SaveRecording 保存到新的 /Game/... 或 /LivingVines/... 路径；原路径不覆盖。LivingVinesTimelineTool 提供 Start Recording / Finish And Save，保存失败后修改路径可再次保存同一 PendingTake。编辑器录制需保持实时视口开启；运行时也可用蓝图录制并在编辑器保存。

Set Timeline 选择保存资产，Seek Timeline / Set Sequence Time 按绝对模拟秒数重建。向后或乱序跳转会重置 GPU 生命周期与随机序列，重播至目标 tick。播放期间禁止未录制的种植、清除、恢复模式及形态修改。SetTimeline(None) 后 SetPaused(false) 可返回交互模式。

Sequencer 对 Field 添加普通 Float 属性轨道 SequenceTime，键值为模拟秒数；不用 Tick 累计驱动。Examples/Sequences/LS_GardenTake 是保存的实例：18 秒、1080 tick、10 个编辑事件，包括局部清除、随机恢复、全清除和重新种植。LV_TimelineStudy 中双击该序列进入 Sequencer；顺序播放和拖动时间均使用同一绝对时间接口。

每条记录最长 600 模拟秒，最多 4096 个事件。达到时长暂停，保留记录供 Finish；事件溢出明确标记无效，禁止保存成不完整的重演。大跨度倒退需重建并逐 tick 重演，当前没有检查点加速。记录资产可 Cook 并在独立游戏中重演；创建/保存 uasset 属于 Editor 模块。当前不包含网络复制或打包游戏的 SaveGame/任意磁盘持久化接口。

## 静态烘焙

LivingVinesBakeTool 选择 SourceField、新 AssetPath、SimpleCollision，点击 Bake。实时或 Sequencer 姿态须暂停并等待 PCG 完成；普通编辑器预览烘焙成熟形态。默认静态材质随插件提供，保存实际展开姿态、颜色和风相位，不携带 PlantState。

输出普通 Static Mesh；在其他关卡使用源 Field 的 Transform 放置。关闭碰撞不使用复杂叶片碰撞，开启创建一个边界盒。最多 2,000,000 三角形，空结果、超预算或已有路径明确失败。工具不自动生成 LOD/Nanite。

## 验证范围

仓库中的 plugin.mjs / support.mjs / art-direction.mjs / plant-quality.mjs / static-bake.mjs / timeline.mjs 执行原工程、全新宿主、真实 D3D12 和 Development 打包验证。验收以实际 GPU 读回、保存资产冷重开、原场景回归和真实帧证据为准。版本标签保留之前各阶段；当前执行结果由仓库 feature_list.json 和 docs/evidence 记录。Fab 发布文件与额外平台版本在效果和功能稳定后整理。
