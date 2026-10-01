# 当前交接：迁移竞品资产做隔离诊断

2026-10-02，codex/natural-ivy。feat-025/M2唯一in-progress，M3暂缓，artTargetStatus=not-achieved。原六条验收不变。

最新检查点docs/IVY-CLIMBING-STUDY.md及docs/evidence/ivy-climbing/checkpoint.json。旧图保留；新增LV_ClimbingCanopy/Supports/LeafStudy、V2六叶网格和配对材质。侧枝攀升0.78、梢端疏叶0.75、同根叶中心间距0.48；原参数默认0。已修图集small叶基364像素的邻叶柄碎片。整株仍重复、生硬、圆柱单侧，不能通过美术验收。

build73221退出0；23真RHI、14小枝、32整株、59四支撑、9视频、29旧叶冠通过。新快照Run1790877187056/SM_Organized，814叶；冷重开IoU .985075/.988805、MAE1.607312/1.514072通过原阈值。当前指纹e99d8b50689eaa999f2773ba01b32148af6d1162054fa03ee2efde2ad58505a0。更早运行的准确指纹保留，不改写。新版独立宿主/Cook未验证；当前全验收不通过。

用户最新明确顺序：先迁移Crazy Ivy工程的资产、相同结构和灯光对照；若不足再迁移它的关卡、移除ivy蓝图接入我们的；再不足则用我们的架构重做其生成方式并吸收评论与现有交互成果。现在执行第一步，暂缓盲调自制叶片。竞品源D:/DOWNLOADS/Crazy_Ivy_58/Plugins/CrazyIvy_UE58及D:/UE5_Projects/CrazyIvyReview_58只读，复制到本项目诊断目录。蓝色预览和空心管专项测试仍未实现。

UE5.8.3 CL58210709；下一次构建用73222以上。用户旧编辑器PID4400不要关闭。D盘约3.2GB，重型宿主用JFA_VALIDATION_ROOT=C:/Users/hc1449/AppData/Local/Temp/JFA-CanopyValidation。删除旧宿主曾被自动审批拒绝，未绕过。没有活动验证子进程。未push。
