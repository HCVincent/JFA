# 曲面阶段运行与 GPU 验证

2026-09-26；UE5.8.2 / D3D12；源码与 Content 指纹 3c2f69eb79af274bcff8c97e12549628feb5c4e518fcfe5d95b1edb7079a2946。

## 已执行

- build：JFAEditor Win64 Development 成功；surface-build.log。
- test：九项注册 JFA.* 测试实际执行并全部 Success；surface-tests.json。零测试、NullRHI 不算通过。
- surface-input：26 条实际控制器输入、GPU 回读与几何/PCG 断言全通过，2670 帧；surface-input.txt / surface-input.log。五张 surface-input-*.png 已审看，包括根数从 3 降至 2、重新种回 3 与保持空白。
- surface-reopen：新进程载入已保存 SurfaceGarden，无重新生成；支撑、藤蔓、三台镜头、Lumen、材质和 1,745 个保存 PCG 实例通过；surface-reopen.log。
- surface-capture：三段主镜头九帧及墙面/树干近景，真实渲染与 passage 断言通过；审查见 surface-visual-review.md。

## 输入与连通证据

相机解投影命中实际支撑面的 floor、wall 和 trunk，左键可以直接在垂直面、树干播种。root limit=3 时拒绝新增；KEEP CLEARED 清掉根部后 3→2，左键再次种植恢复 3，重复两轮无需重置。数字 8 有效、33 被拒绝。清除后实际 GPU coverage=0；重新种植早期=0，稍后=0.999059。

树干周期接缝的刷子到达另一边，图集旁边的墙没有被刷到；接缝实际 GPU coverage 从 0.000045 恢复至 0.997853。封闭墙环内部 coverage=0。单一地面种子经物理连接最终得到上墙 177 节点、上树 50 节点（成熟 >0.9）；障碍节点无几何、子节点不先于祖先显示。隐蔽接缝刷子由内部路径注入，和真实相机可见树干拾取测试分开，不把它说成用户从背面点击。

## 独立 GPU 数值对照

原始 surface-gpu-validation.csv：九个曲面 GPU fixture，对比独立 double Dijkstra；包含不连通图、树干周期缝、显式连接、阻断连接、封闭墙带、开口、无种子、晚种根及运行尺寸。所有误差仍低于原定 0.002 cell-distance units。

运行图 128×96（12,288 节点），保守 225 轮，最大误差 **0.000220478**，RMS **0.000032208**。该 fixture 的 arrival GPU 时间为 1.184 ms、更新为 0.144 ms；仅单次测试计时，运行性能分布另见 surface-performance.md。

CPU 的 BFS 森林只求可行路径成本上界，减少安全松弛轮数，不输出最终 arrival；CPU 编辑图距离仅控制清除权限。GPU 仍计算可达距离、覆盖量与祖先可见性。地面原 JFA 仍是近似欧氏距离研究通道，未冒称曲面路径求解。

## 当前集成进度

原三图捕获已完成；平面与 VineGarden 18 张图逐字节一致，Understory 九张新图审看通过。完整预关闭 gate 的所有 build/test/input/reopen 与四份当前指纹 manifests 检查均通过；共 144 条集成交互断言、九项自动测试、四图重开。仅最后 feature-state 检查因 feat-013/014 尚未关闭而退出 1；原始记录 surface-preclose-verification.json。阶段关闭后的最终完整执行 **退出 0 / PASS full product verification**，2026-09-26T12:57:24Z 完成。证据 surface-full-verification.json：九项真实 D3D12 测试、144 条集成交互断言、四图重开、四份当前指纹 manifests 全通过。surface-final-tests.json 和 surface-final-*-input.txt / surface-final-input-audit.txt 保存本轮报告与关键断言。未用预关闭退出 1 冒充成功；中途被环境中断的一次运行亦单列 surface-final-interruption.json。

## 支持边界

固定参数化折转墙面和闭合倾斜锥形树干；支撑渲染与拾取共享顶点/三角形。额外岩石、蕨类和苔藓属于布景，不参与模拟障碍。墙面缝隙是材质表现；实验 3 的阻断带是可见嵌条与相同网格掩码。当前没有任意扫描 Static Mesh 自动参数化或植物物理碰撞求解。

制作中的失败没有删除：首次树干导引未到达上部，原因是最低采样 V≈0.0052 被错误 .006 边界剔除，修正后实际 GPU/祖先检验通过；初次支撑绕序和过曝修复后重建保存并重拍。早期失败日志保留于 .harness/surface-input-first.log 等本机原始记录。
