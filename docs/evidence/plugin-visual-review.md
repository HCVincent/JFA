# LivingVines 插件迁移视觉审查

2026-09-28，UE5.8.2 / D3D12。指纹 43c3c79b080d3a8d2ba8bf42de4a22e957fd22bc99cef46c07b9cd77d783c3ba。审看实际 UE 保存截图，没有用合成图替代运行证据。

## 原四图

plugin-capture-runs.json 记录12个真实场景进程，36张原始截图保存在 plugin-regression-*.png。按生长、退缩恢复、障碍三行及早期/中期/成熟三列审查了四套联系表。

- Mycelium：扩散细丝、中心抑制空洞及封闭障碍区保持。9张图与081cf03基线逐字节相同。
- VineGarden：实体枝条/叶片逐渐显现、退缩与绕障碍保持。9张图与基线逐字节相同。
- Understory：森林、蕨类、蘑菇、倒木及交织枝条保持；中期抑制显著，障碍区保持空白。动态渲染图与基线非逐字节相同，未以像素一致声称通过。
- SurfaceGarden：墙面/树干生长、曲面退缩、障碍封闭区保持；没有迁移导致的整片缺材质、位置漂移或叶片散开。root-input 两组已通过，另审看 plugin-root-{1,2}-{young,developing,mature,side}.png 共8张：细根尖、单主茎与错位侧枝保持，没有退回五叉扇形。

逐帧文件比较见 plugin-image-comparison.json。性能单独记录于 plugin-performance.md。

## 自包含插件示例

新宿主实际运行两块不同Transform的区域，plugin-host-grown.png：一株位于墙面，另一株位于树干，材质和叶片正确显示。plugin-host-cleared.png：墙面植物消失，暂停的另一块仍保留。plugin-host-replant-young.png：重植刚开始，不立即恢复完整成熟形态。plugin-host-recovered.png：恢复模式已重新长出；此时测试按设计销毁另一区域，画面只保留一块。

这些截图与29项GPU/蓝图断言相互补充。示例用基本支撑几何和程序化叶片，目的为展示独立接入，不把这套基础示例称为新的影视级森林美术。原森林效果完整保留在原项目。

![独立工程生长](plugin-host-grown.png)
![保持清除](plugin-host-cleared.png)

打包程序已通过实际D3D12检查。审看 plugin-packaged-grown/cleared/recovered.png：生长形态、清除效果和另一区域销毁行为与新宿主一致，无丢失材质或编辑器专用对象泄漏。
