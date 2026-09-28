# Living Vines · UE 5.8

C++ / HLSL / RDG 生长模拟，蓝图控制种植、清除和恢复。PCG 负责叶片实例，程序化网格负责连续枝条。每个 Living Vine Field 有独立的 GPU 状态和模拟时间。

## 安装

1. 将本目录放到目标工程的 `Plugins/LivingVines`。
2. 使用 UE 5.8.2 / Windows。启用 Living Vines 后重启编辑器；PCG 和 Procedural Mesh Component 是依赖插件。
3. 源码版本需要 Windows C++ 编译环境。已编译版本也必须匹配引擎版本。
4. Content Browser 的 Settings 中勾选 Show Plugin Content，打开 `LivingVines Content/Examples/LV_Example`。
5. Play 后左键种植，右键拖动清除；B 切换自动恢复 / 保持清空，Space 暂停，R 清空两块区域。

示例输入来自单独的 `LivingVinesExampleInput` Actor。将 `BP_LivingVineField` 用于自己的关卡时，可以完全使用自己的 PlayerController / Enhanced Input；生长区域不会接管输入或摄像机。

## 蓝图使用

拖入 `Blueprints/BP_LivingVineField`，保存引用。鼠标屏幕坐标经 Deproject Screen Position to World 获得射线，传给该区域的 `Raycast Surface`；命中后将返回的世界坐标传给 `Plant At World Position` 或 `Clear At World Position`。遍历多个区域时选择离相机最近的命中。

已有示例函数 `Example_PlantAtWorldPosition` 和 `Example_ClearAtWorldPosition` 是实际可执行的蓝图函数图，不需要写 C++。

| 接口 | 行为 |
|---|---|
| Plant At World Position | 添加一个根，返回是否成功；超出表面、暂停、重复点或达到上限时返回 false |
| Begin Clear Stroke / Clear At World Position / End Clear Stroke | 连续清除笔画；Radius 是世界厘米，默认 90；单独调用 Clear 也可用 |
| Set Recovery Mode | true 保持清空，false 自动恢复；清掉根后释放可种植名额 |
| Set Root Limit | 运行时设置 1–32；降低上限不会删除已有根 |
| Set Growth Speed | 运行时设置 0.05–4 |
| Set Paused | 只暂停这一块区域；暂停时种植和清除被拒绝 |
| Reset Simulation | 清空根和清除状态，重置时间及随机序列，保留配置和暂停状态 |
| Get Active Root Count | 当前占用名额的根数 |
| Surface Point To World | 从内置表面图表 UV 获取世界坐标，可用于脚本种植 |
| On Planted | 成功种植后的蓝图事件，提供区域内 RootId |

运行时参数通过以上 Setter 修改。Details 中 Random Seed、Surface Growth、叶片与材质在开始运行前设置；Initial Plant Locations 使用区域的局部坐标。相同随机种子和操作顺序可以重现结果，不同清除笔画会改变恢复延迟和速度。

## 当前支持范围

- Win64，UE 5.8.2，D3D12 / SM6。
- 平面，及内置的地面—墙面连续图表和圆柱树干图表。
- 放置时的平移、旋转和正数均匀缩放；建议运行期间保持区域 Transform 不变。
- 多块区域相互独立；上限为每块 32 个根。
- 当前是单机运行时系统，没有网络复制或保存游戏状态接口。

Surface Growth=true 使用内置墙面/树干支撑几何；false 使用平面。这里还不是任意 Static Mesh 自动贴附工具，也没有把 arbitrary mesh 的碰撞投射等同于连续表面寻路。若要让它贴合任意场景网格，需要新增表面采样、邻接和跨接缝处理。

## 自定义美术

示例包带程序生成的枝条/叶片材质以及引擎基础平面叶片，不依赖原 JFA 展示工程。原工程的森林、岩石和高精度植物美术保留在原关卡。

可替换 Leaf Mesh / Leaf Mesh B、Stem Material、Leaf Material、Wall Material、Bark Material。Leaf Scale Multiplier 控制叶片尺寸。动态植物材质需要保留示例里的 PlantState 采样与对应索引：枝条 UV1，PCG 叶片 PerInstanceCustomData[0]。普通静态材质不会自动显示渐进生长和清除。

## 验证

项目仓库的 `scripts/plugin.mjs` 提供独立 BuildPlugin、全新宿主工程、编辑器重开、实际 D3D12 运行及 Development 打包验收。验收包括实际执行蓝图图表、GPU 状态读取、不同 Transform 下的 PCG 实例位置、清除后再次种植、暂停隔离与销毁另一区域后的资源存活。

版本 0.1.0 是用于产品化验证的 Beta。Fab 商品页、版本矩阵和发布前素材清单在效果与功能稳定后整理。
