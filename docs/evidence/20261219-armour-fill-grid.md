# 非整数缩放下的防护页填色溢出与伤势页标记错位

用户截图中左侧文字和背景被红色覆盖，右侧人体仍有头部、右臂和小腿。原始图片已画出。这与[调色板图整张缺失](20261204-armour-indexed-blit-blank-screen.md)的旧故障不同。本次依据用户截图、安装目录中的静态图片、Windows x86 3.89.1 原 PE 和 SDL 2.30.0 源码定位。原 PE、SDL2.dll、SDL2_image.dll 与两张 PNG 的 SHA-256 均与该记录一致。

## 三件衣服共用的路径

本机原版 `debug_armour.txt` 和 `CONSTANT.OBJ` 提供以下覆盖位。编号按原表索引，覆盖字节按内存顺序写成十六进制。

| 名称 | 编号 | 覆盖字节 |
| --- | --- | --- |
| 羊毛斗篷 | 149 | `10 7E 00` |
| 亚麻围裙 | 138 | `00 78 00` |
| 羊毛贴身长衣 | 123 | `F0 FE 00` |

三者都覆盖第 11 至 14 位（从零开始）。[原生防护统计页](20261204-armour-coverage-native.asm)的 `FCD79..FCDC9` 按原位选择部位，`FCE6C` 调用 `FC5A0`。后者按 `18EE60` 的原表取坐标，`FC5CE / FC5F9` 对镜像和本位执行 `1144A0`。其中第 13 位用到两侧大腿。本文地址均为 RVA。

`FC732 → FC650` 经 `FC687` 画人体图。`FC936 / FC94A` 依次画 `armour_black.png` 和 `armour.png`。三处都经 `112980 → 112260`，在 `11234A` 用原生普通复制放入主面，返回 `112350`，再于 `112354` 释放源图。`FC98F` 取人体图局部 (98,1) 的轮廓色，`FC9CD` 存入 `619F95C`。原图该色为 RGB `9F6347`，肤色为 `FFDBC7`。

`11454F` 写入当前填充色。`114568 / 1145B1 / 1145F8 / 11463B` 经 `10BC90` 读取四邻。游戏在画布范围内遇到轮廓色或当前填充色才停止扩展。跳过单像素轮廓会让填色进入背景，随后 `FCE90 → D1120` 把已损坏的页面存入菜单缓存。

## 截图中的断点

`modules/adapter/scoped_api.cpp::blit` 原先将整张图片的两个端点换算到物理画布，再让 SDL 在局部矩形内缩放。[SDL 2.30.0 的缩放混合](https://github.com/libsdl-org/SDL/blob/release-2.30.0/src/video/SDL_blit_auto.c#L4419-L4443)从局部半个步长开始取整。`modules/adapter/native_raster.cpp::read_pixel` 和 `pixel` 则分别按整个画布的逻辑格中心和格边缘取色、写色。两套舍入在非整数倍率下会把单像素轮廓放到邻格。

截图宽 1920、高 1030，标题栏下方从纵坐标 29 开始。依本机 `LOGICAL_RESIZE:YES` 和 [SDL 的等比视口计算](https://github.com/libsdl-org/SDL/blob/release-2.30.0/src/render/SDL_render.c#L2187-L2206)，客户区高度 1001 对应视口宽度 `floor(800 × 1001 / 600) = 1334`。这是对截图的静态推导，未实测截图当时的主面尺寸。

原图横向逻辑区间 `[570,770)` 在此密度下为 `[950,1284)`。整图局部步长为 `floor(200 × 65536 / 334) = 39243`，物理列 1026、1027、1028 分别取图内列 45、46、47。填色读取逻辑列 615 和 616 时分别采到物理列 1026 和 1028，跳过了 1027。原始 `truegfx/armour.png` 在图内行 90–92 和 202–205 恰好只有第 46 列承担该处边界，分别对应截图中的左腋下和左大腿外缘断口。逻辑列 616 的完整物理区间应为 `[1027,1029)`，两列都应来自原图第 46 列。

## 修正范围

`windows_armour.inc` 在 `FC687 / FC936 / FC94A` 三次原生图片调用期间标明人体图作用域，随原调用返回收回。首批修正将 `FC687` 限定于防护页的 `FC732`。下文的伤势页补正已将这一处共享人体图的修正扩展到 `FDB13`。新增调用编号为 `18E30..18E32`，没有增加驻留 ABI 或持久化字段。

`native_targets.cpp::blit` 仅在该作用域及 `112350` 返回点选用 `copy_armour_image`。`scoped_api.cpp::blit` 继续完成原逻辑裁剪、目标矩形回写和调色板色键转换。原尺寸普通复制保持不变。需要放大时，每个源列、源行的两个边界均由 `scoped::physical_rect` 按当前主面的完整比例换算，使用与原生填色读写一致的格子。

SDL 将列复制到当次调用的临时 RGBA 面，再按行绘入原生目标。中间复制保留透明通道，最后一次才采用转换图的混合模式。临时面只含当次图片数据，随调用释放。没有读取、比较、保存游戏画布内容或按物品名分支。填色队列、统计、菜单输入、背景保存和重绘均沿原生路径。

## 已有实现待整改

| 文件及位置 | 影响及状态 |
| --- | --- |
| `modules/adapter/native_targets.cpp::promote/replace_surface` | 已有路径会替换、放大原生主面及缓存。原生高清文字目标仍待确认，待整改。 |
| `modules/adapter/windows_armour.inc::fit_header/index_header` | 已有物品标题截断位置由 Mod 计算，影响原生布局所有权，待整改。 |
| `modules/adapter/native_parent_cache_language.inc::armour/family`、`native_hud_language.inc::rebuild` | 已有父页重建依赖保留的页面状态，待整改。 |
| `modules/adapter/native_menu_component.cpp::paint`、`native_menu_model.cpp`、`native_menu_storage.cpp` | 既有公共菜单仍留存记录供重建，影响菜单缓存所有权，待整改。 |
| `modules/adapter/native_image_component.cpp::capture/upsert` | 既有其他图片组件保留素材描述及位置供重建，待整改。本页不登记这些组件。 |

## 防护页 Windows 交付记录

两次均通过根目录 `build.ps1` 队列，仅指定 MinGW 的 `adapter`。已读取两次的请求结果、完整批次日志和发布回执。

| 请求 | 批次 | 结果 |
| --- | --- | --- |
| `684147cfb0ea472387cee1ba39509e2a` | `72f8a401e22d473f89161ed6c228663a` | 模块已编译、链接。原进程在编译期间正常退出。事务 `d238229299114973a9635dcd412c67a0` 连接超时，未进入 ReadyToPublish，未替换文件，无 Applied。 |
| `f4c93e3291aa47b7ba69ac74674ee3a9` | `f973579775d74c0ea65a8697af9fd5fe` | 队列空闲后改为 `-Publish`。沿用上批增量构建结果，事务 `de092b737b6944eb93e5a22ef7f8af71` 成功，未请求运行中交接。 |

正式更新 `package/modules/urwcn_adapter.dll`、`package/metadata/build-hour.txt` 和 `package/release.json`。三份旧文件均先按原相对路径移至 `回收/20261219-000316-de092b737b6944eb93e5a22ef7f8af71/`。新 Adapter 的构建产物、正式文件与清单 SHA-256 均为 `e928b8a2bb668ff52218e14f4f349359247dd763f91cc51a603ca23f41ab0932`。编译保留了函数指针转换、初始化、缩进和未使用函数等既有警告。

本次仅作静态分析和交付编译，未启动游戏、模拟输入、运行测试或执行画面验收。发布范围为本机 Windows 正式目录，未更新分发 ZIP 或 Linux 产物。

## 伤势页补正

核对 [伤势窗口反汇编](20261110-wounds-native.asm) 和本机 3.89.1 原 PE。伤势页也会因局部缩放与整画布取样错位而误判伤痕落点。它只画有限的点和划痕，未调用防护页的四邻填色 `1144A0`，因此没有这条整屏扩散路径。

| 原生位置（RVA） | 静态依据 |
| --- | --- |
| `D7A71 → FDB00 → FDB13 → FC650` | `FC650` 的两处直接调用分别来自伤势页 `FDB13` 和防护页 `FC732`。`FC682` 固定取 `1AA7A0` 的 `armour.png`，`FC687` 画同一张人体图。背景用另一个调用 `FC66C`。 |
| `D7AA9 / D7AC1` | 主面读点为 (668,100)，对应图片内 (98,10)，原始肤色为 RGB `FFDBC7`。游戏把实际取到的整字颜色存入 `61BB620`。 |
| `D7B4D → D7470 → D755C → FD900` | 遍历原伤病记录。`FD96D..FD9D5` 使用原身体部位、左右侧和偏移，随后按原伤型和程度选择 `FD020` 或 `FD2C0`。 |
| `FD196 / FD260 / FD4B2 / FD542 / FD615 / FD68D / FD70C / FD773 / FD7EB / FD86C` | 比较 `10BC90` 的读色与 `61BB620`。例如 `FD191 → FD196` 相等时，`FD1D8 → 10BAB0` 才画该点。原标记次数及范围由游戏控制。 |

沿用上文的列 616 推导。原图第 91 行的第 46 列为轮廓色 `9F6347`，第 47 列为肤色 `FFDBC7`。旧复制使本应是轮廓的格中心取到第 47 列的肤色，伤痕在此处会通过原肤色比较。

`modules/adapter/windows_armour.inc::dispatch` 移除 `FC687` 只允许防护页的条件。现有三个调用点均为已确认的人体图，伤势页只经过其中的 `FC687`。沿用同一同步复制，无新增 Hook、坐标、读写点或缓存。原伤病、随机偏移、颜色比较、文字和菜单均未调整。上列所有权问题仍待整改。

伤势页补正经 `build.ps1 -Toolchain MinGW -Module adapter -Publish` 提交。已读取请求 `dc68f1d565704e4994fb3a72131f8d64` 的结果、批次 `def4a3cc96ba4226a94ee3ff7815d33f` 的完整日志及事务 `e266746acef548eda883998753329fe7` 的发布回执。增量编译和正式发布成功，有既有编译警告。发布时游戏已退出，未请求热加载，未自行运行游戏或测试。

已更新 `package/modules/urwcn_adapter.dll` 和 `package/release.json`，原件先移至 `回收/20261219-001107-e266746acef548eda883998753329fe7/package/`。构建文件、正式文件和清单的 Adapter SHA-256 均为 `741407dae1082e05e04aef14a945d1ed6a25aa0617d4b962a67ef5ce01eb49d8`。
