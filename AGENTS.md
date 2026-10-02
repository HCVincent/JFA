# JFA — 发光菌毯 / Agent entrypoint

UE 5.8.x / Windows / C++ + HLSL + RDG。目标是能生长、退缩、绕开障碍的可交互发光菌毯，不是只有 shader 或截图的原型。

## Startup Workflow
Before writing code:
1. 确认当前目录是本仓库；读取 README.md、feature_list.json、progress.md、session-handoff.md。
2. 查看 git status --short 和 git log --oneline -5，保留用户已有改动。
3. 运行 init.cmd（等价于 node scripts/verify.mjs --harness），再运行 node scripts/ue.mjs doctor。
4. 首次实现必读 docs/PRODUCT.md、docs/ARCHITECTURE.md、docs/VERIFICATION.md；参考资料见 docs/REFERENCES.md。
5. 从 feature_list.json 选择依赖已完成的第一个未完成项；已有 in-progress 则继续它。

## Working Rules / scope
- One feature at a time：最多一个 in-progress。一个阶段通过后直接推进下一阶段，不要每次提交后停下来等用户。
- 用户已授权在本项目实现完整作品、git init、ignore 和分阶段本地提交。常规修复、测试、项目内生成资产不需再次询问。
- 引擎固定 5.8.x；本机验证是 5.8.2。不得悄悄改用 5.7/5.3。
- 核心距离场与状态模拟使用 C++ / HLSL / RDG。Niagara 和材质可用于表现，不能替代核心研究实现。
- Ghislain 的 5.3 工程与课程目录只读；在本项目新建 5.8 工程。必要资产选择性复制并记录出处，不原地升级参考工程。
- JFA 是近似欧氏距离变换，不是障碍路径规划器。障碍绕行必须满足 docs/PRODUCT.md 的可达性测试。
- 技术决策查本机 5.8 源码/API；未知或失败写明。禁止把未运行、空测试集、NullRHI 渲染、静态代码扫描当成 GPU 功能通过。
- 保持验证标准与范围稳定；不得删失败测试、降低阈值或将未完成项改成非目标以制造完成。
- 发现回归可重新打开 done 项，记录原因和证据；不要保留虚假的绿色状态。
- 不提交 Binaries、Intermediate、Saved、DDC、IDE 缓存、机器配置或整份参考工程；Content 和必要 Build 资源可提交。
- 分阶段提交，信息说明行为与目的；不自动 push，不修改其他仓库。新分支使用 codex/ 前缀。

## Verification Commands
- init.cmd / node scripts/verify.mjs --harness：harness、状态、JSON、脚本与路径检查；不代表产品完成。
- node scripts/ue.mjs doctor：只检查本机 UE 与 Win64 编译平台。
- node scripts/ue.mjs build：JFAEditor Win64 Development build。
- node scripts/ue.mjs test：真实 RHI 的 JFA.* Automation Tests，零测试或缺报告失败。
- node scripts/ue.mjs launch：打开 JFA 编辑器；使用手册与验证步骤见 docs/VERIFICATION.md。
- node scripts/verify.mjs：完整 build + test + 当前源码对应的视觉/性能证据门槛；项目未创建时必须失败。

## Definition of Done
M2 当前返工合同见 docs/IVY-CONTACT-REWORK.md：贴附/承叶/探索枝职责及离面/重力/再接触必须真实验证；同镜头正面、侧面、有叶、无叶图不可缺失。最大离面距离和自由节点数量不能单独证明叶群厚度或美术通过。
一个功能 done only when：行为实现、对应 verification 实际通过、feature_list.json 中 Evidence 引用存在且有结论、依赖完成。每项 requiredEvidence 是最低要求，不能用 harness 通过代替功能通过。
全部完成还要求真实 UE 场景可交互；growth / retreat / obstacle 三段视觉证据；GPU 对照与误差数据；重开编辑器后仍能复现；完整 verify 通过；干净且可重启的 Git 检查点。

## End of Session
1. 修复本次引入的问题，保存真实验证命令、退出码、日志/截图路径与未完成项。
2. 更新 feature_list.json、progress.md；在 session-handoff.md 写精确下一步和运行进程/日志位置。
3. 审查 diff，分阶段 git commit。clean restartable state 不等于隐藏失败；若被外部条件阻塞，保留可恢复检查点并明确 blocked。
4. 正常完成一个阶段后继续下一阶段，直到产品完成或确有无法自主排除的阻塞。
