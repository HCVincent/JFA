# 攀升枝形与叶面体积：未验收检查点

2026-10-02，UE 5.8.3 / D3D12。M2仍为唯一进行项，影视级美术未达成。保留上一版所有地图和资产。

## 本轮变化

新增可选参数 `LateralUplift`、`TipLeafFalloff`、`LeafSeparation`，均默认0以保留旧配方。新预设分别使用0.78、0.75、0.48：侧枝先展开再朝偏好方向攀升；最后三分之一减少叶密度；同根内过近的叶中心不再同时接受。最后一项是叶中心间距控制，不保证不同根或所有叶片三角形互不相交。

新增六个 `SM_OrganizedIvy_*_V2` 曲面三LOD叶片，加强拱起、扭转、叶尖下垂；`M_LV_ClimbingLeaf` 与静态材质配对。原V1保留。扫描图集中small叶轮廓碰到邻叶叶柄，产生微小悬浮碎片：逐像素与三LOD轮廓检查定位364个相邻alpha像素，使用不覆盖本叶alpha的局部遮罩排除，并通过真实微距截图确认。

## 在UE查看

插件内容 `/LivingVines/Examples/CinematicStudy/`：

- `LV_ClimbingLeafStudy`：单枝与单叶中性对照。
- `LV_ClimbingCanopy`：原墙、灯光、相机及317/911/2027三个种子。
- `LV_ClimbingSupports`：墙角、窗洞、圆柱、拱券，八株稀疏/茂密/檐口配方。

![整株实际渲染](evidence/ivy-climbing/whole-audit/canopy-front-317.png)

![叶团近景实际渲染](evidence/ivy-climbing/whole-audit/canopy-cluster.png)

这些图片仍显示重复叶形、局部明暗生硬、枝团过于整齐的问题；圆柱偏单侧，拱券层次不足。不是影视级或Fab交付验收。孤立叶微距改善不能代替整株评价。

同一317种子在未做叶间距排除时为1055叶，强度0.8时为517叶，最终0.48为814叶。其余两个种子为963、894叶。三个方案留图与原始几何统计，不用“叶更多”作为美术通过标准。

真实运行录像：[12.1秒整株生长](evidence/ivy-climbing/video/growth.mp4)、[4.1秒同叶展开](evidence/ivy-climbing/video/unfold.mp4)。帧由UE实际输出，固定10fps编码。

## 验证

[checkpoint.json](evidence/ivy-climbing/checkpoint.json)保留每次命令、退出码、日志、准确源指纹与失败历史。build73221通过；23真RHI Automation、14小枝、32整株、59四支撑、9录像、29旧叶冠检查通过。新增静态快照包含814叶、413512叶三角形、160618枝三角形。

冷重开保持原门槛IoU≥0.96、MAE≤4：近景0.985075/1.607312；整株0.988805/1.514072。冷重开报告中的快照计数字段未填充，零值不是实际零几何；数量采用创建快照时的报告，图像比较独立执行。

测试曾因夹具清空吸引子数组、留下旧空间索引而崩溃；修复夹具为标记已服务后全部通过。没有删除断言或降低门槛。新版独立宿主/Cook尚未验证，旧版通过结果不覆盖本轮。原始帧性能包含截图/读回/同时开启编辑器开销，不作为预算通过。

```powershell
node scripts/ue.mjs build --suffix=73221
node scripts/leaf-study.mjs assets --climbing
node scripts/leaf-study.mjs whole-assets --climbing
node scripts/leaf-study.mjs capture --climbing
node scripts/leaf-study.mjs whole-audit --climbing
node scripts/leaf-study.mjs bake --climbing
node scripts/leaf-study.mjs bake-reopen --climbing
node scripts/leaf-study.mjs supports-assets --climbing
node scripts/leaf-study.mjs supports --climbing
node scripts/leaf-study.mjs video --climbing
node scripts/ue.mjs test
node scripts/ivy-canopy.mjs audit
```

下一步按用户新指示做资产/算法隔离：先把Crazy Ivy枝叶资产迁到独立诊断目录，在相同生成结构和镜头下替换；若仍有差距，再复制展示关卡移除其生成蓝图、接入本插件；必要时根据实际实现建立适配自身GPU/交互架构的生成路径。原竞品工程只读。蓝色预览和空心管专项测试仍未实现。
