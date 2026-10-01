# 当前交接：枝叶关系返工后继续整株美术

2026-10-02，codex/natural-ivy。feat-025/M2唯一in-progress，M3暂缓，artTargetStatus=not-achieved。用户要求继续实施。原M2六条验收条件不变。

本检查点见docs/IVY-LEAF-STUDY.md和docs/evidence/ivy-leaf-study/checkpoint.json。OrganizedFoliage默认关闭；新图LV_LeafStudy与LV_OrganizedCanopy、六个SM_OrganizedIvy_*_V1、配对Organized材质。PCG明确选型+稳定色调、梢端幼叶、真实曲面叶、显示曲线细分。原节点环在数组开头，模拟/叶柄索引不变。旧图完整保留。

UE5.8.3 CL58210709，build73217退出0；23真RHI测试、14小枝、29整株、29旧叶冠通过。新静态快照/LivingVines/Art/LeafStudySnapshots/Run1790867883007/SM_Organized；冷重开近景/整株IoU .987735/.991739，MAE 1.561451/1.476777通过原门槛。最终指纹5ffa85de80788dc1f9e1cee6f66a2131ae2892230cd1158c64678f6fd1335644包含两个新增快照；较早交互/小枝运行指纹不同，准确历史已记录。新版独立宿主/Cook未验证，不借用旧结果。

明确未完成：横向分层骨架、叶片纸片感和左右明暗差异仍大；扫描叶基附近有小碎片；叶背没有独立扫描；非水密枝叉；蓝色骨架预览与空心管专项场景未实施。继续先改整株覆盖和叶面体积，用固定三个种子/原镜头审看，不用密度测试/概念图代替美术达标。

失败已修复：曲线细分StateUV自引用Add触发TArray断言，改先复制再Add；bake runner误把新增资产当作意外改动，仅写入模式允许变化，冷重开仍只读。原始失败日志保留。D盘现约4.6GB（PDB无损NTFS压缩），新大体积宿主用JFA_VALIDATION_ROOT=C:/Users/hc1449/AppData/Local/Temp/JFA-CanopyValidation。删除旧宿主曾被自动审批拒绝，未绕过。用户旧编辑器PID4400不要关闭，重新构建用73218以上后缀。当前没有验证子进程；未push，参考目录/其他仓库未修改。
