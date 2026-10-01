# 枝叶关系返工：小枝与整株对照

2026-10-01。M2 / feat-025 继续进行；这是可运行的美术迭代，不是影视级验收。此前地图、预设、材质和六叶网格保留。

## 在 UE 中查看

开启插件内容，在 `/LivingVines/Examples/CinematicStudy/` 打开：

- `LV_LeafStudy`：Baseline、Organized、Variation 三株约 110 cm 的小枝。同一照明与镜头规格，前两株同种子。使用保存的 StudyFront/StudySide 相机比较。
- `LV_OrganizedCanopy`：新枝叶规则应用到原 300 × 300 cm 墙面、相同的三个种子、原镜头和灯光。`LV_IvyCanopy` 保留为上一版对照。

运行后仍使用 LMB plant、RMB remove、B recovery mode 等已有交互。旧编辑器进程加载的 DLL 不会随磁盘上的后缀构建自动更新；重新打开工程才会使用这次编译结果。

## 本次实现

### 叶片有枝条归属

Art Preset 新增 `OrganizedFoliage`，默认关闭，需要 NaturalFoliage。一个枝条身份控制共同的尺度、色调、主要叶型与倾斜；单叶只叠加较小的独立变化。叶色身份使用根、枝条和节点的稳定种子，不再由世界坐标计算。

枝梢随进度缩小、偏嫩色；末端使用叶池最后一个网格，其余位置在成熟网格中选择。内置叶池顺序为 long、round、broad、small、fresh、young。替换自己的资源时，将幼叶放在最后；颜色和几何角色应配套制作。

PCG 使用 LeafMesh 属性明确选择网格，并按顺序写入 StateIndex、LeafTint 两个实例浮点数据。旧模式保留原来的 Weighted Selector 和单个 StateIndex。记录重演保存完整的预设对象与叶池。

### 叶面与枝干

新增六个三 LOD 的 Sculpted 叶网格，保持图集坐标，改变拱起、杯状、扭转和叶尖下垂。动态图与静态图共用材质色彩配方；提高原来被压暗的底色、调整粗糙度/透光，并区分叶片两面。仍使用已有摄影图集，尚未提供独立扫描的叶背、破损或卷边资源。

渲染枝段新增四段曲线细分，偏移受限并检查禁入区域。原模拟节点环放在顶点数组开头，原位置不变；叶柄仍连接实际节点，GPU 数量仍为每根最多 2048 个节点。新增顶点使用已有节点生命索引，不新增模拟节点。该细分减轻折线感，**不等于分叉水密融合、连续表面碰撞或完整自由空间藤条**。

静态烘焙读取 PCG 的 LeafTint 并存入原有 UV 数据；BakeTool 的默认材质配对识别新材质。否则移动后重算颜色或使用旧材质，都会破坏动态/静态外观一致性。

## 实际审图结论

![相同原镜头下的新版整株](evidence/ivy-leaf-study/canopy-front-317.png)

![同一植株的石墙近景](evidence/ivy-leaf-study/canopy-hero.png)

改善：嫩叶集中在梢端；同枝不再无序混用等概率叶型；叶面纹理与叶团暗部更容易辨认；背面镜头实际拍到叶片；枝干显示不再直接受稀疏节点线段限制。

仍不足：横向分层的枝架与部分均匀排列仍明显；侧向明暗对比仍大；叶片仍有纸片感；扫描图集叶基附近存在小碎片；内置叶背与叶正面仍共享扫描内容；分叉不是水密融合。与 Crazy Ivy 的成熟覆盖、探索枝和垂挂组合仍有差距，不能给出无依据的质量百分比。

![单叶正侧近景](evidence/ivy-leaf-study/leaf-face.png)

![同一叶片反侧，拍摄时隐藏遮挡的支撑墙](evidence/ivy-leaf-study/leaf-reverse.png)

## 验证与边界

实际结果、源指纹、日志和失败记录见 [checkpoint.json](evidence/ivy-leaf-study/checkpoint.json)。命令：

```powershell
node scripts/ue.mjs build --suffix=73217
node scripts/leaf-study.mjs assets
node scripts/leaf-study.mjs whole-assets
node scripts/leaf-study.mjs capture
node scripts/leaf-study.mjs whole-audit
node scripts/leaf-study.mjs bake
node scripts/leaf-study.mjs bake-reopen
node scripts/ue.mjs test
```

小枝检查真实 GPU 生长、PCG 个数、材质实例数据及实际使用的叶型；整株沿用原有 3D 清除、恢复、满额回收、重种与回放断言。静态对照保持 IoU ≥ 0.96、MAE ≤ 4 的原门槛。通过技术检查不会自动批准美术；本次没有将独立宿主/Cook 的旧结果冒充新版结果。

后续继续按同镜头迭代叶团轮廓、枝架层级、叶面体积、扫描碎片和枝叉。蓝色骨架预览、真实空心管内外表面的专项场景另需实现/验证；这次结果不能替代它们。
