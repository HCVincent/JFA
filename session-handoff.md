# 当前交接：M2视觉不通过，先做整株美术返工

2026-10-01，codex/natural-ivy。最新用户要求“跟Crazy Ivy对比，重新分析设计”。本轮只审图、分析、写设计和纠正状态，没有修改产品代码、材质或资产，也没有启动M3。下一步入口：docs/IVY-ART-REDESIGN.md。

feat-025/M2为唯一in-progress；M3 planned/暂缓，artTargetStatus=not-achieved。此前M2标done已撤回：植株呈叶串，缺真实空间枝叶团，默认单叶重复且近景材质/枝叉不够可信。旧视觉记录明确标为被复审推翻，不删除原图和失败日志。M1历史技术与裸枝证据保留，不冻结其形态配方；修改骨架后须回归M1。

下一次实施从两件事开始：先修scripts/archive_ivy_foliage.mjs的验收写入方式，归档不能自动生成passed=true或覆盖人工拒绝；然后在单一约3m墙面完成覆盖团/短枝簇/探索枝的形态样段，固定三个种子及正侧面。最小必要的受限空间枝叶随后接入真实父子生命/3D清除/重演，再完成材质资源、动态/烘焙/宿主和四支撑验收。暂不按docs/SCENE-CONSTRAINTS-CONTRACT.md启动整个M3。不要把静态形态样段或参考图当作Runtime插件完成。

保留的M2技术证据：22实际D3D12测试；主工程/新宿主/Cook各72检查；M1无叶22、旧四图98、旧记录62；冷重开、微距和全株严格静态对照均通过。原产品指纹bb15867249e02c8e510c7fd5677a6b8e9109eb6c761c9872a46c9c3995ddaf2e，本次产品输入未修改。综合acceptance.passed=false是视觉拒绝，不是伪造技术回归。node scripts/ivy-foliage.mjs verify应因视觉接受不完整退出1，harness应通过。

最后产品命令日志.harness/ivy-final-console.log、.harness/ivy-final-install-console.log。最终独立宿主.harness/runs/2026-10-01T06-56-41-410Z-ivy-foliage-host-fe132ec6/artifacts，Cook.harness/runs/2026-10-01T07-00-03-918Z-ivy-foliage-package-f139d415/artifacts。完整命令/退出码见docs/evidence/ivy-foliage/acceptance.json.runs。冷快照灰材质已修复并实图确认；EOSShared退出线程单次崩溃原日志保留，同命令重跑通过。

用户原编辑器PID4400未操作，原记录加载旧DLL。验证使用官方ModuleWithSuffix73142；本轮未启动编译/Cook/UE验证进程。M2资产和代码为此前工作，本轮保留为未接受的检查点；不移动main、不push。原v0.6.0及M1检查点a3e1d17保留。

边界：当前没有生产级Free/Reattached；M0 VineSpatialLife只是原型。叉非水密；独立背面/厚度资源缺少；合并烘焙LOD0；性能预算未通过。独立宿主冷快照曾有RenderData Bounds初始NaN警告，后续实际构建/渲染/Cook正确，仍需M5处理派生数据稳定性。素材文件整理最后处理。

复审检查已执行：harness退出0，doctor退出0；M2 verify在视觉门槛退出1，符合当前未通过状态。42个本地链接有效，产品指纹不变；检查记录docs/evidence/ivy-art-redesign-review.json。未接受的M2原型与本次重设计一并保留为本地检查点，不push。
