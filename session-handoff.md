# SurfaceGarden — root fix completed

2026-09-27，分支 codex/surface-growth。feat-000..015 DONE，无活动功能。本次根部修复已通过最终完整验收，检查点随此文档本地提交；不push。旧版本标签 surface-garden-v1（ac1b65b）保留。

## 修复与查看

每株一个贴面的细根尖与连续主茎；侧枝分散在不同高度、从母枝内部渐变长出并延迟萌发。取消原点击点的五叉等粗扇形。跨表面导引也接在不同主茎节点，共享GPU祖先。保存的 SurfaceGarden 预览已刷新，原三图地图/材质及场景布景相机灯光保持。

运行 run-surface.cmd 或打开 /Game/Maps/SurfaceGarden Play；LMB种植、RMB清除、B切恢复模式、LIMIT1–32、C切摄影机。查看 docs/evidence/root-visual-review.md 的墙面和树干孤立根部近景。

## 最终验证

指纹 8a31379e2a9f9c68f68bf2894984dc3360e2ef1dac7aeaf1086035aa8f1c3289。node scripts/verify.mjs 于 2026-09-26T18:28:32.300Z 退出0：9项真实D3D12测试、158交互断言、四图重开与四份匹配清单全部通过。root-full-verification.json、root-tests.json、root-surface-gpu-validation.csv 保存证据。最大曲面误差0.000220478，小于原预算0.002。主镜头GPU中位10.993ms/p95 12.212ms，测量范围见root-performance.md。

原三图重新采集；平面/VineGarden18张逐字节一致，复用旧图；Understory九张重采审看。新增八张孤立根部、九张曲面主镜头和五张清除专项画面均审看。

失败记录保留：初次编译问题已修复；旧独立游戏锁DLL已正常关闭；Understory一次引擎退出异常复测正常；预关闭 gate 因截图路径索引笔误退出1，修正后最终完整通过。详情 root-validation.md，未将失败计成功。

## 维护

root-input 已纳入完整 gate，禁止用密集成熟画面替代孤立根部检查。surface-refresh只更新保存地图的植物预览；surface-reopen仍是纯检查。自动验证进程均结束，随后为用户打开的交互预览进程会在本机 .harness/root-launch.log 记录。下一次编译如DLL占用，先确认对应本项目游戏进程再正常关闭，不终止无关编辑器。

下一效果方向仍是受表面约束的方向引导/Space Colonization；本次请求仅修复根部，未扩大范围。素材授权整理仍为效果完成后的低优先级。
