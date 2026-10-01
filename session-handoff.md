# 当前交接：进入离面、重力和再接触；M2未艺术验收

2026-10-02，codex/natural-ivy。feat-025/M2唯一in-progress，artTargetStatus=not-achieved；原六条验收未改。用户授权先原始资产隔离，再原关卡去掉竞品ivy生成器放我们的，最后自身架构复刻行为并结合评论改善。前两步已完成且发现实际缺陷，第三步只完成第一版多枝梢贴附生长，不是完整Crazy Ivy复刻。

第一检查点8eae6ca：docs/IVY-ASSET-ISOLATION.md；Statics81和Demo布景77文件迁移到内容挂载/CrazyIvy，源D:/DOWNLOADS/Crazy_Ivy_58/Plugins/CrazyIvy_UE58和CrazyIvyReview_58只读。临时C:/Users/hc1449/AppData/Local/Temp/JFA-CrazySceneMigration保留原插件代码用于复制关卡后清除22个生成器；本项目无竞品生成器代码/蓝图。原未清理rootmap不复制。实际修复导入法线反向和全局细分爆炸，原图/失败/同镜头修复对照均保留。墙/环/房屋新图节点25920/17200/14950，步长30/30/60cm。30cm房屋超32768失败保留。

当前ExploringGrowth默认false，开启后轮流推进枝梢、明确父枝连接、固定种子、禁入约束和母枝渐细；每根2048预算不变。实现VineExploringGrowth.cpp及VineMeshSurface.cpp中的独立分支。原三支撑图/Game/Diagnostics/CrazyIvy/LV_ExploringIvy；灰墙/石墙图LV_ExploringNeutral；同目录DA_ExploringIvy预设。旧Adaptive/Aligned/缺陷复现场景都保留。默认自己的动态叶片；原始CrazyIvy叶片材质只在诊断脚本冻结成熟后替换，尚未适配动态展开/清除。

验证：build73229；26真D3D12、32运行交互/清除/恢复/容量回收/重演、15成熟对照；10秒静态快照/LivingVines/Art/LeafStudySnapshots/Run1790886928048/SM_Organized，320可见叶。冷重开IoU .985524/.986592、MAE1.235883/1.178480通过原门槛，实际非空图像已看。当前指纹540febe457cc54948c4ac16f2d2cd55b6da4ed837a578e742373da468c0f45a0；更早不同指纹不改写。精确命令/日志/退出码/截图：docs/evidence/ivy-exploring/checkpoint.json以及ivy-asset-isolation/scene-exploring。新版宿主/Cook和完整产品验收未完成。

精确下一步：在此算法上实现带支撑碰撞的贴附/脱离/重力/再接触状态，屋檐和用户空心管专项先行，避免只把短枝抬高伪称垂挂；保留GPU父子生命/空间clear/重演。再处理叶群密度、受结构约束的颜色/大小/朝向，以及参考叶片动态材质适配。原场景selected案例max_number=10000、density_multiplier=3是配置上限/采样次数，不是已测实际性能。蓝色预览、剪枝、方向锚点和独立障碍按Fab反馈继续。仍不可宣布影视级达成。

UE5.8.3 CL58210709；下次构建suffix73230以上。用户旧编辑器PID4400不要关闭；加载新DLL需另开或用户自行重启。D盘约0.8GB，C盘约52GB，重型宿主用C盘。只做过旧PDB无损压缩；旧宿主删除曾被自动审批拒绝，未绕过。无活动验证子进程。未push。
