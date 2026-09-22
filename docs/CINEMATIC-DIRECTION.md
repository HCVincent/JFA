# UNDERSTORY / 林下的呼吸

保留版本：vine-garden-v1 标签指向 4c85743；新分支 codex/cinematic-understory。旧地图与材质不重建，新场景 /Game/Maps/Understory 使用独立材质。

视觉目标：摄影机贴近一块被植物重新占领的潮湿林地。中央不对称、弧线交织的根系作为主体；蕨类、苔藓、风化木与散石形成前景遮挡和后景暗部。暖色斜逆光照出叶脉，冷青低亮发光标记生命活动；避免全画面等亮的绿色线网。保留能读出生长进程的开放土壤，不均匀填满所有空间。

主镜头用较低机位与长焦感压缩层次，宽银幕构图、轻微景深、柔和空气透视。完整宽镜頭负责交互/绕障碍，细节镜头负责材质与叶片层次。资产以实机材质质量筛选，不能以资产数量代替最终画面。

技术边界：核心仍为 C++ / HLSL / RDG，PCG 装配叶片。额外表现参数只在新场景启用。场景生成、保存与重开必须实际验证，保持原版的回归标准。影视级是美术目标，未经过真实画面审查前不作为通过结论。

## 实现与材质核查

- 主干采用 16 边环、连续法线与沿周向 UV 的正确切线，副股绕主股形成螺旋；根部接地、中段抬升。GPU 父链约束保留。
- PCG 装配扫描黑莓枝叶，使用原始主材质确认的 ART.R 透明度通道；颜色 Alpha 并非该资产的透明度。贴图为 Masks 采样。
- 蕨类、苔藓、倒木与蘑菇构成前后层次；扫描岩架的开放底面不适合这一观察角度，最终背景改用完整石块。
- 主体菌菇使用原始网格的项目内衍生版本，通过 UE Geometry Scripting PN Tessellation 细化，原始复制资产未改写。
- 三台真实 CineCamera（42 / 65 / 32 mm），16:9 画幅、手动焦距与景深；微距镜头 f/2.8。Lumen 为软件追踪，硬件光追未开启；新场景运行时开启虚拟阴影，退出恢复原值及原有优先级。
- 漂浮孢子与外围植物是布景；活动藤蔓才受核心状态驱动，不将布景误标为模拟结果。

本机 API 依据：UE 5.8 GeometryScript/MeshSubdivideFunctions.h（ApplyPNTessellation）、MeshAssetFunctions.h（CopyMeshFrom/ToStaticMesh）、MaterialEditingLibrary.h（原始材质连接检查）、IConsoleManager.h（SetWithCurrentPriority）、DynamicRHI.h（RHIGetGPUFrameCycles）。

最终主镜头收紧为 42 mm / f2.8；65 mm 微距用于菌菇、叶缘及细微生物发光，32 mm 俯视用于完整路径阅读。成熟枝条仅保留断续的低亮细纹，强光集中在活动生长前沿。
