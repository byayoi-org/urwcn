# 键帽和面板底图的黑线

2026-12-14。用户截图中，竖线贯穿多个键帽，底栏浅色背景也有一条贯穿上下的细线。静态分析定位到 Windows 版汉化在非整数缩放时留下的贴图接缝。范围限于下列共用绘制调用。

## 拼接位置

本机《不真实的世界》Windows 3.89.1，Steam Build `26139145`。磁盘 `urw.exe` 的 SHA-256 为 `c6ed73642c1b1cb1f86b818c7586224398c2f0554f6114ced31bc40ff071806d`。下表为 `build/analysis/windows-3891-native-full.asm` 中扣除首选基址后的 RVA。

| 原生位置 | 绘制过程 |
| --- | --- |
| `103ABE`、`103BFD` | 帮助页为底栏和正文分别创建软件渲染器。汉化的 `create_software_renderer` 按各自表面尺寸设置缩放。 |
| `114F41`、`114FB0`、`115016`、`115088` | `114D20` 从原图集 `A1C2028` 创建纹理，依次复制左端、逐字符中段和右端。左端宽 7，中段宽 8，右端宽 7。游戏按逻辑宽度推进。 |
| `116780..11682B` | `1166C0` 从同一图集按行列拼面板。每块最多 160×160，末块取剩余宽高，`1167FC` 提交复制。地图相关的 `E3084`、`E3A9A`、`E557A` 也调用此函数。 |

原图集的源矩形以图像像素为单位。旧 `modules/adapter/native_targets.cpp::copy_texture` 对这类纹理直接传递逻辑目标矩形。[SDL 2.30.0 的 RenderCopyF](https://github.com/libsdl-org/SDL/blob/release-2.30.0/src/render/SDL_render.c#L3236-L3243) 分别缩放位置和尺寸，[软件后端 SW_QueueCopy](https://github.com/libsdl-org/SDL/blob/release-2.30.0/src/render/software/SDL_render_sw.c#L216-L234) 再分别截去小数。因此 `trunc(x*s) + trunc(w*s)` 可能比下一块的起点 `trunc((x+w)*s)` 少一个像素，露出底色。纵向同理。

## 修正与范围

`modules/adapter/native_targets.cpp:269–302` 在原有复制入口按返回地址 `114FB6`、`11501C`、`11508E`、`116802` 识别上述四处调用。通过 [SDL_RendererInfo](https://github.com/libsdl-org/SDL/blob/release-2.30.0/include/SDL_render.h#L58-L79) 和当次缩放值区分绘制路径。仅软件渲染器在非整数缩放下把原矩形两端按同一规则换算到像素，再用两端之差得到宽高。相邻两块因而共享边界。

复制期间缩放设为 1，原图集源矩形只提交一次，返回前恢复两个方向的缩放。[SDL_RenderSetScale](https://github.com/libsdl-org/SDL/blob/release-2.30.0/src/render/SDL_render.c#L2332-L2339) 仅写缩放值。视口、裁剪、字体、逻辑坐标、输入和滚动沿用原路径。没有扫描像素、保存绘制序列或叠加补线。其他纹理仍走原有源矩形处理。

## 交付

根 `build.ps1` 以 MinGW、`-Module adapter -Reload -TargetPid 516` 提交。已读取下列请求结果、批次日志和发布回执。

| 项目 | 记录 |
| --- | --- |
| 请求 | `build/.compile-queue/results/f520b95501d74f0ab2cdcad26f411e32.json`，成功 |
| 批次 | `build/.compile-queue/batches/a51ae43517f549368af3b998d918c698.log`，增量编译链接成功，SDL 动态绑定有 42 条函数指针转换警告 |
| 正式发布 | `build/mingw-x86/stage/e5bfeb6739a24218b942d27f26b4281d/publication-result.json`，更新 `package/modules/urwcn_adapter.dll`、`package/metadata/build-hour.txt` 和 `package/release.json` |
| 旧件 | 三件先移入 `回收/20261214-161647-e5bfeb6739a24218b942d27f26b4281d/package/`，保留原相对路径 |
| 热更新 | Windows PID `516` 返回 `ReadyToPublish` 和 `Applied`，Adapter 第 2 代。构建件、正式件、清单和回执的 SHA-256 均为 `01585171040630ab6f3cb22c5420f097b85f1dad3dadb48dd4690984fdbdd6cc` |

正式 DLL 的静态反汇编在 `66A42B78..66A42B9E` 比较四个返回地址，`66A42D95` 和 `66A42DAF` 计算宽高差，`66A42DE7` 复制后在 `66A42E02` 恢复缩放。旧画面随原生组件重绘更新。未启动游戏、模拟输入或运行测试，实际画面待用户验收。此前完整 ZIP 未重打。

## 既有待整改项

`modules/adapter/native_targets.cpp:126` 的 `create_surface` 扩大帮助页表面，`:348` 的 `replace_surface` 与 `:503` 的 `promote` 替换主画布和缓存目标。原生高清文字目标仍待确认。`modules/adapter/windows_keyboard_help.inc:162–187` 的 `invalidate_body/rebuild` 在语言刷新时由 Mod 退役原生资源并重入构建，影响缓存和重绘生命周期，仍待交回原生 UI。此次接缝修正没有扩展或解决这些问题。此前[帮助页接入记录](20261110-keyboard-help-native.md)中的密度和缓存说明只描述当时实现。
