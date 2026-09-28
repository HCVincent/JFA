# 插件阶段验证

源码指纹 43c3c79b080d3a8d2ba8bf42de4a22e957fd22bc99cef46c07b9cd77d783c3ba，UE5.8.2。plugin-installation.json 保存真实命令、时间、退出码与原日志位置；对应 plugin-*.log 为版本控制内副本。

BuildPlugin 已通过 UnrealEditor Development、UnrealGame Development / Shipping。空白宿主独立编译和保存重开成功，5个插件资产无 /Game 或 /Script/JFA 依赖。原工程、新宿主、实际打包的 Win64 Development 程序各通过29条D3D12/GPU/蓝图断言，总87条。

覆盖：执行蓝图函数图、每区独立状态纹理、不同位置/旋转/均匀缩放的PCG叶片世界坐标、上限1和非法33、清根释放名额、保持清空、重植从幼态开始、暂停区域隔离、自动恢复、速度边界、销毁邻区后GPU资源存活、reset后重新生长。packaged-audit执行的是真实Cook后的程序。

原四图的12次真实渲染采集通过，36张画面已审看。原四图9项真实GPU Automation、158项交互断言、四图重开及孤立根部全部通过，见 plugin-preclose.json。预关闭命令仅在最终状态检查因feat-016仍为in-progress而退出1，未将这个退出码当完整通过；关闭有证据的阶段后执行最终总验收。

失败记录：独立插件UHT要求所有暴露属性/函数显式Category，已修复；新测试宿主的私有PCH路径和直接PCG链接依赖已修复。BuildCookRun先遇到ZenStore不可达，随后本地Cook因VC运行库预检返回1；改本地Cook存储并安装UE随附运行库后，完整BuildCookRun exit0且打包实测29项通过。没有忽略Cook错误，也没有降低GPU阈值。早期脚本摄像机API及重复new_level失败已修正，最终资产保存、重开通过。

最终总验收于 2026-09-28T14:31:48.217Z 完成，`node scripts/verify.mjs` 退出 0，输出 `PASS full product verification`。9 项真实 D3D12 Automation 测试、158 项交互断言、4 次地图重开、独立插件验收及 4 份当前指纹清单全部通过。最终命令与各子进程退出码见 plugin-full-verification.json；plugin-tests.json 为本次最终测试报告。预关闭失败作为历史保留，不是最终状态。

版本控制中的 plugin-*.log 副本仅规范化换行和行尾空白；未删减诊断内容，原始字节日志保留在 plugin-installation.json 所列 .harness/runs 路径。
