# JFA — Bioluminescent Mycelium

UE 5.8 的 C++ / HLSL / RDG 图形学研究作品：可交互、会生长、退缩并绕过障碍的发光菌毯。

当前仓库阶段以 feature_list.json 为准。初始交接仅完成 harness；尚无 UE 产品实现，不能运行菌毯。第一项工作是创建并编译 JFA.uproject。

## 开始

本机目录：D:/UE5_Projects/JFA。先读 AGENTS.md，再运行 init.cmd。
命令行有 Node 时可直接运行 node scripts/verify.mjs --harness；所有脚本只依赖 Node 标准库，无 npm install。
本机 Node 不在 PATH，init.cmd 会使用已确认的 Codex bundled Node；详情见 docs/ENVIRONMENT.md。

## 文档地图

- docs/PRODUCT.md — 视觉目标、交互、验收及非目标
- docs/ARCHITECTURE.md — 距离场、传播、UE 资源生命周期的初始决策
- docs/VERIFICATION.md — 构建、真实 GPU 测试和视觉证据
- docs/ENVIRONMENT.md — 本机路径、工具链与 CET 回退方式
- docs/REFERENCES.md — Ghislain 工程与算法资料
- docs/HARNESS-DESIGN.md — 从本地课程提取的设计及适配理由
- feature_list.json — 唯一机器可读任务状态
- progress.md / session-handoff.md — 发现与下一步

## 常用命令

    init.cmd
    node scripts/ue.mjs doctor
    node scripts/ue.mjs build
    node scripts/ue.mjs test
    node scripts/ue.mjs launch
    node scripts/verify.mjs

环境路径来自 .harness/local.json（不提交），可参考 harness.local.example.json。UE_ROOT 环境变量优先于本地 engineRoot。
实际进程输出保存在 .harness/runs；精选的报告/截图与结论保存并提交到 docs/evidence。源代码签名使用 node scripts/verify.mjs --fingerprint 获取。

本项目在已有 Codex JFA 任务中实施，用户要求 GPT-6 Astra / High；模型由任务工具设置，文档本身不会切换模型。
