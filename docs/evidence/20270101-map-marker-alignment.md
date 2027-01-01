# 地图标记：操作文字错位与背景竖线

对象：《不真实的世界》Windows 3.89.1，Steam Build 26139145。以下地址为磁盘 `urw.exe` 的 RVA，基址 `00400000`，SHA-256 `c6ed73642c1b1cb1f86b818c7586224398c2f0554f6114ced31bc40ff071806d`。依据用户截图、PE 指令、字体文件、现有渲染日志和源码静态分析，未运行游戏、注入、模拟输入或测试。

## 原生键帽、选择框与字形

- `E452D/E461E/E463D → CFD10` 输入 `ENTER.Edit text`、`DEL.Remove`、`ESC.Exit`。原 [CFD10](20261110-known-map-untranslated-native.asm#L1270) 在 `CFDF6 → 114D20` 绘制，之后才以点号分隔键名和后缀，并在恢复目标之前登记宽度。
- `114F67` 取键帽瓦片数，`114FD0..115025` 每块推进 8，`1150A2/1150BF/1150FA` 用该格数推进后缀。原汉化按比例字体量键名并向上取整到整格，但离开 `CFDF6` 后，`CFEAA` 又按 ASCII 字节计格，`CFECB` 也按字节加上前缀。截图中 ENTER 在字形路径占四格，选框按五格扣除。问题在两个度量入口，不在地图位置或鼠标换算。
- `windows_renderer_text.inc::key_tiles` 让地图按钮的 `114F67` 和 `CFEAA` 对同一键名、同一目标使用同一整格度量。`CFEB6` 将键宽含原 10 单位边距写入行 `+E4`，到 `CFECB` 时 EDX 仍为该行的字节偏移。整行度量复用此值，计入一个分隔格和后缀实测宽度，边距只计一次。由原 `CFED2` 写行 `+D8`，`D0910..D0930` 消费两宽之差，`D0594..D05E4` 使用原行命中。未改动行位置、选择框、鼠标、快捷键或玩家输入。
- `117AD5..117AFB` 从 `URW.FNT` 读入 256 份 8×10 字形，`10BE80` 按每字 80 字节取点，`10BFF1..10C01C` 使用原字框。本机字体 SHA-256 `4fbe9f69319d8dc01f0dfdd765d5019239995317f21230e56adc980fde83ebbb`。上述键名、操作后缀和 `Set color` 原字身占第 0..6 行，后三行留白。`114D40` 的文字起点与 `CFE45..CFE4D/D091D..D0930` 的选框按七行字身对齐，而非十行整格。此前 Mod 将字身按整格居中，导致汉字贴近下边框。
- `windows_hud_map_text.inc` 只在这三个动作和 `E45F8` 借用原字身度量。`hud_native.inc` 在原字形调用中使用 Render 新增的 `draw_renderer_cap`，`immediate_renderer.cpp` 按当次输出比例换算字身上下界，字体字号、字宽、行高和调用坐标不变。玩家的两行文字和 `E4B60` 的自定义名称不使用该字身。原操作号、请求结构和驻留 ABI 不变，Adapter 与 Render 同批交付。

## 背景拼接

`E4188` 创建逻辑 600×130 的目标，`E4224 → 1166C0` 以原图集的 160 单位宽图块铺底，末块取剩余宽度。截图三线正对应 160、320、480 的接缝。`115150` 构造图集时在相邻区域放置不同素材。`1167E5` 每块新建图集纹理，`1167FC` 复制子矩形，`116803` 直接销毁。

本机已有 `debug_renderer.txt` 显示 Direct3D 硬件加速、缩放质量 2。[之前的接缝修正](20261214-atlas-tile-seams.md)只处理软件后端截断。[SDL 2.30.0 的复制入口](https://github.com/libsdl-org/SDL/blob/release-2.30.0/src/render/SDL_render.c#L3195-L3235)以图集整体计算子矩形纹理坐标，[Direct3D 后端](https://github.com/libsdl-org/SDL/blob/release-2.30.0/src/render/direct3d/SDL_render_d3d.c#L688-L697)对非最近邻模式使用线性过滤，放大时边缘可混入相邻列。

`native_targets.cpp::copy_atlas_tile` 同时限定为标记编辑或选择面板（`E4224/E4A1D` 的同步作用域）、原面板复制返回点 `116802` 和硬件路径，只给本次临时图集纹理指定最近邻。未更改全局画质、整窗纹理、软件拼接、其他面板、原生分块与销毁顺序。没有扫描游戏像素、另存页面或补绘遮挡线。

## 既有待整改项

`modules/adapter/native_targets.cpp:249–271` 仍改变标记目标分配尺寸，`:408,564` 的 `replace_surface/promote` 仍替换并放大主画布及缓存，原生高清目标接口待确认。`modules/adapter/native_renderer_component_binding.cpp:488–528` 的 `snapshot/paint_known_map` 仍留存组件并参与地图重建，影响原生缓存所有权。此次修改没有扩展这些机制，亦不表示这些问题已经解决。

## 交付

- 源码：调整 Windows 适配器和字形渲染，未改词库、启动器、驻留库或游戏文件。
- 编译：根目录 `build.ps1 -Toolchain MinGW -Module adapter,render -Publish`，请求 `bf4c6aae954943ee94ca490f8713f23d`，批次 `754db40704aa4030bf5af3891c20be5f`。已读取请求结果及批次日志，两个目标均成功编译链接，仍有既有函数指针转换、初始化、缩进及未使用函数警告。
- 正式发布：事务 `a27bc9003c734a08a4a41dd1a6059aab` 回执成功。构建件、`package/modules/` 正式件和 `package/release.json` 三方 SHA-256 一致：Adapter `37580535f0de95375f9006f69f024c1c99a532b33074e6bd2a6c6dd3537e5581`，Render `00f9a95217cc51084871e743fd90347935bad0382c9504fa1ea56edf3d2e9ff7`。
- 旧版 DLL 和清单已按原路径归档至 `回收/20270101-194117-a27bc9003c734a08a4a41dd1a6059aab/package/`，回滚时三件需配套恢复。发布前未发现运行中的游戏，没有请求热加载。正式发布不代表画面验收。
