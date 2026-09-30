# 默认植物与电影样段

入口：/LivingVines/Blueprints/BP_LivingVineCinematic。给它配置已烘焙SupportData，选择DA_IvyLush或DA_CordateWrap，按ApplyArtDirection生成预览；Play后使用PlantAtWorldPosition、ClearAtWorldPosition、SetRecoveryMode等原有蓝图函数。旧BP_LivingVineField和四套旧地图保留原配置。

PlantDevelopment开启真实GPU萌发年龄驱动：年龄从连通Life>0.02后累计，清除归零，节点名额复用用根编号/根内序号重置年龄。RGBA分别是连通存活、局部覆盖、萌发年龄秒、展开进度。关闭时保留旧状态通道。LeafUnfoldSeconds为0.1..30模拟秒；LeafWindAmplitude为0..0.75局部cm。模拟暂停冻结展开及风动；编辑器预览显示完整叶片。

两种默认叶片带叶柄、曲面、非矩形轮廓、连续法线和UV；每片800三角形。材质包含细叶脉、成熟色变化、双面透光及微粗糙度。默认枝干用插件内纹理与实际半径展开。侧枝从母枝内部连续接出并逐步改变切线，不在根部放射堆叠。

新地图/LivingVines/Examples/LV_BotanicalStudy包含森林前中后景、双预设、阴影与气氛、宽镜和近景审计相机。选择性复用项目现有森林几何/纹理，已复制到插件并重绑材质，不要求原工程/Game内容。来源是已有A32选择性引入资源；素材文件整理按用户要求在最终效果后处理。

静态烘焙已通过共享HLSL/CPU姿态与真实GPU对照；Sequencer录制、保存和重演工作流见TIMELINE.md。
