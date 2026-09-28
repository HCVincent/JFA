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

## 2026-09-22 compiler discovery recovery
UBT full build initially failed to discover MSVC although actual cl.exe files exist. Local msvcRoot now opts into a junction under .harness/sdk/HostWin64/Win64/VS2022/<version>, and UE_SDKS_ROOT is set only for the build process. This uses the installed UBT AutoSDK discovery path without changing Engine or Visual Studio. NoUBA avoids the unrelated UBA null-reference initialization failure. The junction and machine path remain ignored; no toolchain binaries are copied. Full build result still determines success.

UE 5.8 always uses the UBA executor; -NoUBA only disables detouring. Source inspection traced the null-reference to CommonApplicationData lookup. Build now supplies UBA_ROOT=.harness/uba explicitly. Earlier claim that NoUBA avoids initialization was incorrect; it does not.

Runtime findings: RTX 4060 Ti, 16107 MB dedicated VRAM, driver 591.74. Default Zen loopback service was unreachable; scripts use InstalledNoZenLocalFallback DDC graph. UE reports installed VC redistributable 14.44.35211.0 below required 14.50.35719.0. Bundled installer attempts (quiet, no restart, including explicit local TEMP) returned 0x80070003 before creating a log. This is unresolved. Python saved the baseline map successfully, but commandlet exit was 1 because the preflight redist error is counted. Do not describe that commandlet run as passed.

Final launch behavior: scripts/ue.mjs launch uses -unattended to avoid the unresolved prerequisite dialog, and windowsHide:false so the intended interactive window is visible. Background tests/captures remain hidden. Normal Editor Python execution now saves/reopens assets with explicit script success assertions and exit 0; this supersedes the baseline commandlet route without concealing its historical failure. Windows Graphics Capture cannot provide screenshots (SetIsBorderRequired 0x80004002); engine screenshot output and accessibility keyboard input were used.

## 2026-09-28 插件打包环境修复

首次独立 BuildCookRun 在 ZenStore 连接失败处终止。验收宿主的 ProjectPackagingSettings 设 bUseZenStore=False，保持 IoStore/Pak 输出，使用本地 Cook 文件，不修改全局 Zen 服务。第二次 Cook 完成资源处理，但旧 VC++ 14.44.35211 预检错误导致 exit 1。

本次发现 installer 的 /log 路径使用 Windows 反斜杠后能正常运行；直接执行 UE 随附 vc_redist.x64.exe /install /quiet /norestart /log D:\UE5_Projects\JFA\.harness\vc-redist-upgrade.log，安装14.50.35719.0成功，exit3010（建议重启），未自动重启。旧 forward-slash 路径尝试仍返回0x80070003，保留失败记录。后续新进程的 Cook/运行结果决定当前验证状态，不把安装成功代替产品通过。
