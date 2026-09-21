# 本机环境与恢复

2026-09-21 只读发现：
- 项目 D:/UE5_Projects/JFA（真实目录，初始为空）；用户消息中的反斜杠转义不另建新目录。
- UE D:/UE5/UE_5.8；Build.version 为 5.8.2 / CL 56702186。
- 参考 D:/UE5_Projects/GhisJFA_UEProject53_3Jan2024；EngineAssociation=5.3。
- 课程 D:/code/learn-harness-engineering；HEAD ea746b29b40a2629a59f85aeced9389477abfb7c，读取时 clean。
- Node C:/Users/hc1449/.cache/codex-runtimes/codex-primary-runtime/dependencies/node/bin/node.exe，v24.19.0；不在 PATH。
- Git 命令可用，2.44.0.windows.1；已有用户身份，无需修改全局 Git 配置。
- UE 自带 .NET Engine/Binaries/ThirdParty/DotNet/10.0/win-x64/dotnet.exe，10.0.203。
- UBT -Mode=ValidatePlatforms -Platforms=Win64 输出 Win64 VALID，exit 0；这不是完整 C++ 编译证据。

## 已知工具现象
exec_command 启动报 Windows CET fatal error。不要反复换 PowerShell 然后停工，也不要改系统安全设置。可用 node_repl 的 fs 读写及 child_process.execFile/spawn（windowsHide:true、参数数组）执行真实 Git/.NET/UE 程序，已验证可用。
示例：通过 tools.mcp__node_repl__js 导入 node:child_process，以 execFile(Node绝对路径, ['scripts/verify.mjs','--harness'], {cwd:项目绝对路径,windowsHide:true}, callback) 执行同一入口。保持可复用脚本，不复制临时验证逻辑。
长编译/UE 进程输出重定向 .harness/runs；记录 PID，短轮询并继续向用户提供有意义进展。

vswhere 返回空列表，但 C:/Program Files/Microsoft Visual Studio/2022/Community 存在，且 UBT 平台验证通过。完整编译才能确定编译器健康；不能据 vswhere 空输出认定未安装。
nvidia-smi 返回 Failed to initialize NVML，不能据此断言没有 GPU。使用 UE RHI 日志确认实际渲染硬件。
全局 BuildConfiguration.xml 存在过时 ParallelExecutor/MaxProcessorCount 警告；本次不修改全局配置。若影响编译，优先项目局部参数并记录。

## 路径配置
.harness/local.json 已配置本机 engineRoot/referenceRoot/courseRoot，Git 忽略此文件。
新机器复制 harness.local.example.json 到 .harness/local.json 并填写真实路径，或使用 UE_ROOT。
使用 init.cmd 自动寻找 JFA_NODE、PATH Node、用户目录中的 bundled Node。无需下载依赖。
引擎切换和全局安装不是默认解决方案；先验证真实错误并在本项目范围修复。
