# 美术预设与空间引导验证

UE 5.8.2 CL56702186，Windows D3D12/SM6，RTX4060Ti16GB。产品指纹 8710e251053669f029448e3ce6cb9b266ac915d218a3d84c3414ec3d7e7a2103。

13/13 实际 RHI Automation 测试通过。新增 GuideContract 检查旋转盒、端点都在盒外时的穿越、茎半径膨胀、方向切平面投影、密度平滑权重和非法预设；ThinVolumeGPU 用独立 double Dijkstra 对照三个真实 GPU 夹具。固定误差预算0.002，实测最大误差0.000002921。两道封闭薄隔断远侧181/188节点保持不可达，带缺口的隔断可绕行，padding节点不可达。原11项测试保持通过。CSV与报告见 art-direction/gpu-oracle.csv、automation-tests.json。

原工程、独立空白宿主、Development 打包程序分别通过33项实际蓝图/PCG/D3D12断言：保存预设、固定种子节点与叶片复现、方向及场景引导改变路径、叶与侧枝密度改变、密度0保留茎、非法配置事务回滚、旋转缩放区域转换、薄禁入边界阻止点击及茎/完整叶片边界、幼株到成熟、暂停、保持清除、名额回收、再种和随机恢复。保存数据及示例地图在原工程和独立宿主冷重开通过。构建/安装记录和全部退出码见 art-direction/installation.json。BuildPlugin Editor/Development/Shipping 构建通过；Shipping只有编译验证，实际打包运行使用Development。

默认旧场景继续使用原生成分支；启用美术预设/引导需要烘焙支撑数据。应用配置会重置当前模拟并重新种配置中的初始点，运行中点击根系不会自动保留。引导是应用时快照，体积移动后需ApplyArtDirection。当前阶段不包含影视级默认资产验收；下一阶段负责。

修复记录：C++局部变量遮蔽和double到float列表初始化编译错误已修复；Python读取受保护资产字段已改为公开初始位置；新宿主审计模块显式添加ProceduralMeshComponent依赖以修复链接错误。失败日志留存.harness，未删测试或改变误差标准。
