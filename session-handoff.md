# 当前交接：接触返工已验证，M2美术继续

2026-10-02；分支codex/natural-ivy；基线4179dc5保留。feat-025/M2唯一in-progress。合同docs/IVY-CONTACT-REWORK.md；最终源码/资产指纹f442e64043b7b0d09eb866559f67fbd8f4bf97ed9958a68ba3fdd2ac49f6b3ad。准确运行、图片、失败与审图结论均在docs/evidence/ivy-contact。艺术决定rejected，不是用户批准，不启动M3。

## 已验证

- ContactCanopy默认关闭保留旧行为；分开贴附/承叶/探索，取消新模式按深度抬升，速度积分重力、离面硬限、再接触、局部半径间隙、空心管转角、薄壳隔离。
- 主轴优先预算、次级承叶枝、空间相关叶群、实际叶柄管基点和物理尺度、配对材质。根部近景发现平切端面后已修成贴面细尖渐粗。
- UE5.8.3 build73240、27真RHI测试、32对照/校准检查、29新模式运行交互与29旧模式回归；冷重开IoU .976506/.979527，MAE1.319693/1.318449，原门槛不变。
- 新图 /Game/Diagnostics/CrazyIvy/LV_ContactIvy 和 LV_ContactNeutral，旧图不覆盖。17张固定镜头有叶/无叶/近景已实际查看；逐叶/节点与层次分区统计在capture/measurements.json。原参考同条件比较仍未达到影视级：环覆盖不均、墙偏叶带、屋顶覆盖有限。

## 精确下一步

1. 保持M2继续，用当前同镜头原始图片诊断密集区域有效叶面覆盖和叶带问题，不能用最大离面距离代替体积，也不能再全枝抬高。不要通过增加根数、改变镜头/光照掩盖固定夹具结果。
2. 可继续改承叶簇组织、实际可见叶面交叠与枝叶比例；任何代码/资产改动需重新绑定真实证据。GPU交互、预算、薄壳、根部过渡和冷烘焙继续回归。
3. 当前独立宿主/Cook未重跑，旧通过只代表旧版。视觉通过后还需完成原M2的宿主/Cook/性能门槛；完整产品verify未通过。

## 环境和运行

用户旧编辑器PID4400保留，仍加载旧代码；不要擅自关闭。新任务构建用suffix73241起；最后成功73240。当前无本轮UE验证子进程待处理。原始CrazyIvy只读。本轮未push。

最新状态索引：.harness/contact-build.json、contact-tests.json、contact-capture.json、contact-study-whole-audit.json、contact-study-bake-reopen.json；叶片旧模式为leaf-study-whole-audit.json。最后一组控制日志为.harness/contact-final-*-root.log。所有当前指纹相同。D盘曾紧张并导致证据复制失败，压缩旧生成PDB后重试成功；最后观测可用约31GB，无需删除证据。

归档：node scripts/archive_contact.mjs。验收：node scripts/contact-canopy.mjs verify；当前应在技术核验后因明确美术拒绝退出1。不得将该失败改成PASS或篡改visual-decision.json批准。

## 2026-10-02 — Git LFS 发布修复补充

用户明确批准应用迁移并上传codex/natural-ivy。当前分支17个未发布提交的UE资产、图片和视频改用Git LFS；源码/资源实际内容不变。原c2c4877历史保留本地分支codex/natural-ivy-before-lfs-20261002，SHA映射见docs/evidence/git-lfs-commit-map.csv。既有未提交产品工作保持原位且未加入本次提交；M2/feat-025继续in-progress，美术拒绝不变。

迁移/上传证据及最终远端核对以docs/evidence/git-lfs-push-repair.md为准；本机备份、字节校验、原换行日志、推送输出在.harness/push-repair-20261002。原证据中的旧SHA可用备份分支定位。后续正常git add/commit/push即可使用LFS；新克隆需安装/拉取LFS，不能把指针文本当成UE资源。不推送原历史备份分支或旧标签来重传超限二进制历史。产品下一步仍按上文接触/叶群返工执行。

实际首次迁移发布exit0；远端codex/natural-ivy与本地迁移头3c7ef0d一致，1458/1458对象可下载且独立材质读回SHA256一致。分支已跟踪origin/codex/natural-ivy；同分支后续发布本次文档检查点。下一轮无需重复迁移；既有未提交返工仍待其自身真实产品验证，不以此次Git发布当作产品完成。
