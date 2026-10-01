# 当前交接：隔离诊断完成，进入多枝梢生成返工

2026-10-02，codex/natural-ivy，feat-025/M2唯一in-progress，artTargetStatus=not-achieved，六条原验收不变。最新诊断docs/IVY-ASSET-ISOLATION.md；精确证据docs/evidence/ivy-asset-isolation/checkpoint.json。原asset-only、scene-before-normal-fix、scene-after-normal-fix、scene-adaptive四组实图各15检查，技术通过不等于美术接受。

已迁移Statics81文件+Demo布景77文件到独立内容插件CrazyIvyReference（挂载/CrazyIvy）。原下载包和CrazyIvyReview_58只读；原生成器代码仅在C:/Users/hc1449/AppData/Local/Temp/JFA-CrazySceneMigration临时宿主加载，复制场景后删除22个生成器。原始未清理主地图未放入本项目。资源SHA256清单已保存。

当前/Game/Diagnostics/CrazyIvy/LV_CrazyIvyLivingVinesAdaptive保留原场景灯光，3个LivingVines区域替换原墙/环/房屋，原播种位置。新烘焙法线按作者方向，局部细分30/30/60cm；旧Aligned（法线修复）、LivingVines（缺陷复现）、Scene（清空生成器）不覆盖。房屋30cm超限，未改32768上限。默认显示自己的动态叶片；原CrazyIvy材质只在asset-isolation静态冻结对照加载，未支持本项目展开/清除。

build73227、25真D3D12测试、29旧叶冠检查通过。当前产品指纹68117eeeb5ff6cd8714f1fa889f783d01022f44305865e00458d40c7d0ff0b02；单独的早期指纹不回写。当前宿主/Cook及全verify未通过，美术仍弱（墙面窄、房檐无垂挂）。下一步按用户授权在自身C++/RDG架构中实现多枝梢共同分配生长预算，之后贴附/脱离/重力/再接触；结合Fab反馈保留起点诊断/预览修剪/方向锚点/独立障碍/确定性姿态差异和低面数。

UE5.8.3 CL58210709；下次build suffix73228以上。用户旧UE PID4400不动。D盘约1.6GB，C盘约53GB；仅无损压缩过旧PDB，未删除旧宿主，重型验证用C盘。没有活动验证进程。未push。
