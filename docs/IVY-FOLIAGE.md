# M2：立体常春藤叶簇与近景发育

**2026-10-01 状态纠正：美术验收撤回，M2重新in-progress，M3暂缓。** 下文为已实现技术的说明，不代表叶簇体积或默认效果已被接受。返工依据见 [美术重设计](IVY-ART-REDESIGN.md)。

本阶段在 M1 自然骨架上加入可近看的真实叶面、连体叶柄和有疏密变化的叶序。完整影视级美术目标仍未达到；复合障碍、真实离面垂挂、工作台、性能分档和最终镜头长期仍按 M3–M7 规划，但先完成M2整株形态返工。

## 打开效果

新关卡为 `/LivingVines/Examples/CinematicStudy/LV_IvyFoliage`。启用显示插件内容后可在 Content Browser 打开，或执行：

~~~powershell
node scripts/ue.mjs launch /LivingVines/Examples/CinematicStudy/LV_IvyFoliage
~~~

四类支撑保留固定种子 317、厘米尺度与正侧面相机。上排展示 Dense，下排展示 Sparse，并在拱券使用附着式 Ledge。默认一株、Keep Cleared，可通过示例鼠标控制播种/移除；运行时 Root Limit 接口仍为 1–32。旧地图、v0.6.0 和 M1 无叶关卡保留。

## 默认资源与结构

| 项目 | 实现 |
|---|---|
| 叶片几何 | `SM_NaturalIvyLeafV4` / `SM_NaturalIvyYoungLeafV4`；15.5 / 11.5 cm 叶面，物理弯曲和连接叶柄 |
| 三档网格 | 每片 508 / 158 / 56 三角形；正常展示自动选择 LOD，未强制全场 LOD0 |
| 叶面 | A32 的 4096² Ivy CA / N / AORMH；真实照片叶脉、轮廓、细小起伏与粗糙度 |
| 叶柄与叶序 | 起点与母茎节点严格重合；左右交替、受限随机倾角、顶端缩小、沿单枝弧长的间距包络；尚非真实空间枝簇 |
| 幼叶和旧叶差异 | 幼叶较小，年龄驱动展开与色差；成熟照片保留斑痕，高身份色相区间提供受限旧叶色差 |
| 茎材质 | 同一 GPU 年龄驱动幼茎绿色/较低粗糙度向木质颜色/粗糙度过渡 |
| 生命周期 | C++ / HLSL / RDG 状态仍为权威，PCG 只装配；暂停冻结年龄及风相位 |

三种预设差异：

| 预设 | 叶密度 | 叶间距 cm | 分枝密度 | 离面倾角参数 | 用途 |
|---|---:|---:|---:|---:|---|
| Sparse | 1.15 | 14 | 1.35 | 0.65 | 可读的主次枝与间隙 |
| Dense | 1.80 | 12 | 1.85 | 0.80 | 更多枝叶，但当前视觉仍呈叶串，待返工 |
| Ledge | 1.75 | 9 | 1.50 | 0.90 | 倾向檐口方向的**附着**结构 |

Ledge 在 M2 不产生 Free / Reattached 段。M3 将完成有限垂挂和接触约束。当前背光使用 Two Sided Foliage 与由颜色派生的透光色；没有专门的厚度贴图或独立背面摄影资源，不能把它描述成实测叶片透射模型。后续成片审看仍需处理整体构图、物种变体和环境融合。

## 资源与身份

选择性复制来源为 `D:/P4V/A32/Content/Environments/SceneRP/02Vegetation/PGVegetation/Textures`，原目录只读。具体文件、大小及 SHA256 随阶段证据保存。先试用的 512 图集因微距质量不足被拒绝，未进入交付资源。

CA 的 A 通道用于轮廓，AORMH 的 G 通道用于粗糙度；该线性纹理使用 Linear Color sampler。高光/透光处理包含艺术调整，不把未验证的通道冒称金属度或测量厚度。素材授权文件整理或资源替换仍在效果定稿后收尾。

Natural Foliage 默认为 false，旧预设和记录保持旧路径。新叶片由 Root / Branch / Node 身份派生随机序列，PCG 选网格的点种子也用稳定身份，清除前株造成数组压缩时不会重排存活株。保存的 PCG Graph 若仍引用旧网格/材质，资源变更时会重建匹配图；正常刷新复用图。

## 动态与静态材质

新动态叶/茎与静态叶/茎各有明确配对。Bake Tool 默认识别内置 Botanical / Natural Ivy 资源对；自定义资源可关闭 Auto Default Material Pair 并明确选择静态材质。

静态烘焙读取暂停时的真实 GPU 生命周期，保留叶片展开、风姿态、颜色身份与茎年龄；静态材质不读取 PlantState 或 Runtime Render Target。快照位于独立的 `/LivingVines/Art/IvySnapshots`，旧三份烘焙基准不变。关卡中隐藏的 IvySnapshot 用于独立 Cook 检查，不叠加在可编辑预览上。

BakeField 的当前合并输出使用源 LOD0；微距和全株逐图对照因此明确将动态来源也固定在 LOD0，并冻结邻株。对照使用同相机、FXAA、固定曝光与去除表示相关的 GI/阴影/时序缓存；普通展示及宿主/Cook运行保留其实际渲染配置和自动叶 LOD。门槛保持：前景不少于 1000 像素、轮廓 IoU ≥ 0.96、前景颜色 MAE ≤ 4/255。

## 验证入口

~~~powershell
node scripts/ivy-foliage.mjs build --suffix=73142
node scripts/ivy-foliage.mjs tests
node scripts/ivy-foliage.mjs reopen
node scripts/ivy-foliage.mjs bake-reopen
node scripts/ivy-foliage.mjs audit
node scripts/ivy-foliage.mjs regression
node scripts/ivy-foliage.mjs host
node scripts/ivy-foliage.mjs package
node scripts/ivy-foliage.mjs verify
~~~

assets / bake / link-snapshot 是新资源的作者操作，日常查看无需执行。重新作者操作会使现有证据过期，应重新执行验证。build suffix 用于保留正在运行的旧编辑器，新进程读取新模块；旧进程不会自动变成新实现。

验收文件在 [阶段证据](evidence/ivy-foliage/visual-review.md)。正常实机审看覆盖四支撑正/侧面、Sparse/Dense/Ledge、背光、根/叉/叶柄/芽尖、展开连续帧、清除与再种。性能 CSV 包含捕获和同步读回开销，并有用户旧编辑器并行运行；它是诊断数据，不代表 M5 的干净性能预算已通过。
