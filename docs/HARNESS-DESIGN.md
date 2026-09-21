# Harness 设计来源与适配

本次以用户指定的 D:/code/learn-harness-engineering 为方法来源，读取时 HEAD ea746b29b40a2629a59f85aeced9389477abfb7c，工作区干净；没有更新或修改课程。
已研读 README、CLAUDE、中文首页、课程 harness-creator 技能、templates、create-harness.mjs、validate-harness.mjs 和实现辅助函数；按本项目长期 GPU/UE 运行需求读中文 L02–L12，以及 memory/lifecycle 参考。

## 采用的核心
- L02/L03：五个系统围绕真实项目工作：instructions、state、verification、scope、lifecycle；仓库保存目标、选择、结果和下一步。
- L04：短 AGENTS.md 作为路由，产品、算法边界、验证分开。
- L05/L06：先完成可运行 harness 和 Git 检查点；已有 JFA session 再实现产品，冷启动无须重猜上下文。
- L07/L08：一个 active feature；每项行为、依赖、验证与 evidence 显式化。完成一个后继续推进，不误解为整个会话只允许做一个。
- L09/L10：算法测试、UE 真 GPU 集成、真实交互与视觉观察各有证据；编译和截图文件存在不是全部验收。
- L11：UE 日志、Automation JSON、GPU readback/误差、性能数据支持诊断；不引入与小项目无关的遥测服务。
- L12：有语义的阶段提交、状态更新和精确交接；不为“干净”删除用户工作或掩盖失败。

## 有意适配
课程脚手架默认输出 init.sh，且没有 UE 检测；通用无 manifest 路径只 echo 一条提示。因此本项目采用相同的小型工件模式，手工适配 Windows init.cmd 与无依赖 Node 脚本，不运行生成器复制泛用占位任务。
课程 validator 只识别 init.sh，英文标题与关键词参与评分。我们会运行并保留真实结构报告，但不为满分制造无用 shell 文件；真实入口的执行结果更有价值。
课程 L02 正文使用“指令/工具/环境/状态/反馈”，README 和 maintained skill 使用“指令/状态/验证/范围/生命周期”。这是分类粒度不一致；本项目按 maintained skill 的工件划分，同时在环境与验证脚本覆盖工具和反馈。
课程 L08 说 passing 不可逆；发现回归时不可逆会制造假状态，因此本项目允许带证据重开已完成项。源码变更还会使最终证据 fingerprint 失效。
课程中部分示例的成功率数字和“测试证明无缺陷”是课程陈述，不作为本项目效果证据。结构评分通过不代表作品成功。

## 首次实施后的评估
检查已有 JFA session 是否能只读本仓库继续、是否能运行入口、是否识别不可达障碍测试以及是否产生真实 UE 画面。只有这些实际结果能验证 harness 的有效性。
