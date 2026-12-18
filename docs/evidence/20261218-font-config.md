# 不真实的世界 · 汉化字体配置与 Windows 交付

## 配置与生效时机

沿用 dfcn 的 `font`、`font_index`、`font_pixels`、`font_scale`、`min_font_pixels` 及固定字号优先规则。dfcn 的 `data/runtime/config.ini` 和 `src/dfcn.cpp::unified_font_pixels` 使用其游戏的字体图集作为基准。本项目沿用自身的原生字格校准，倍率 1.0、下限 0 保留既有字号。固定字号和下限按逻辑像素填写。见[配置示例](../../README.md#自定义汉化字体和字号)。

渲染模块通过 `HostApi::package_path` 的父目录定位 `urwcn_config.ini`。本地发布和玩家首次加载时都只在文件不存在时从模板创建。发布清单只收录 `package/urwcn_config.default.ini`，根目录的个人设置不参与发布替换。启动器原有的游戏目录配置保持独立。

`modules/render/font_config.cpp::FontConfig::load` 按 UTF-8 读取配置，在所选文件中按编号选择字面。留空使用[各平台原有默认值](../font-rendering.md#字体与后端)。文件不可读时模块初始化返回失败。字体须包含固定参考集及词库所需字形，沿用已有字形检查，无字体替换链。

Windows `src/loader/host.cpp::unload_translation/reload_translation` 在两次 Shift+F5 之间退役、重载渲染模块。旧模块关闭字体并释放度量及光栅缓存，新模块初始化时读取配置。正常启动也经过同一加载入口。配置不在每次绘字时轮询。

## 字号与原生边界

- `modules/render/immediate_text.cpp::surface_text` 和 `immediate_renderer.cpp::renderer_text` 都从 `FontEngine::font` 取得同一配置下的字体。前者使用目标表面与逻辑尺寸之比，后者使用当前原生渲染器的缩放。测量和绘制共享最终字号、基线和自然宽度。
- `modules/render/font_engine.cpp::select_size` 对选定字号采集完整参考集的墨迹范围。自动校准仍使用[字格与描边的原有预算](20261110-font-cell-calibration.md)。倍率或下限改变最终字号时重新从轮廓生成字形。固定字号直接按目标垂直密度换算。游戏行距保持不变，普通文字放大后可能与邻行重叠。
- `modules/adapter/hud_native.inc:118–136` 读取三个状态框的实际内区底边和文字原点。`modules/adapter/module.cpp:286–297` 仅在这些调用中给行高和字面预算传入同一可清除高度。因此这三个框在两种字号模式下都要求完整参考集落入原生可清除范围，详见[原生指令和残影原因](20261111-hud-condition-native-cell.md)。本次未调整适配模块、输入动作或原生控件。

## 编译与正式发布

通过根 `build.ps1 -Toolchain MinGW -Module render -Publish` 提交。已读取请求结果、批次日志和发布回执。

| 项目 | 记录 |
| --- | --- |
| 请求 | `build/.compile-queue/results/4e0fb41dbbed4b7bad8728b3baa2b381.json` 成功 |
| 批次 | `build/.compile-queue/batches/046095cdc71a43aaacbfeb9aa24c6ae8.log` 编译、链接完成。既有 SDL 动态绑定处报告 21 条函数指针转换警告 |
| 发布事务 | `build/mingw-x86/stage/72f20aafb073456ca2739508e4d989a2/publication-result.json` 成功 |
| 正式位置 | 更新 `package/modules/urwcn_render.dll`、`package/metadata/build-hour.txt`、`package/release.json`，新增 `package/urwcn_config.default.ini`，根目录已创建 `urwcn_config.ini` |
| 回收 | 三件旧文件先移入 `回收/20261218-233718-72f20aafb073456ca2739508e4d989a2/package/`，保留原相对路径 |

正式渲染库与模板的 SHA-256 和清单一致。发布前未发现运行中的游戏进程，未请求热发布。Windows 正式文件已更新，Linux 仅更新共用源码。未启动游戏、运行产物或测试，实际画面未验收。

## 既有待整改项

| 位置 | 影响与状态 |
| --- | --- |
| `modules/adapter/native_targets.cpp:126,348,503,539`、`src/linux/native_targets.cpp:277,320` | 既有代码扩大或替换原生表面、纹理及缓存，影响原生资源生命周期。两端原生高清文字目标仍待确认，资源替换路径待整改。 |
| `modules/adapter/native_renderer_component_binding.cpp:42–53,488–519,574–599` | 留存、复制及序列化组件集合，重建地图时参与纹理替换，影响游戏的缓存与重绘管理，待交回原生 UI。 |
| `modules/adapter/windows_keyboard_help.inc:162–187` | 语言刷新时退役原生资源并重入构建，影响帮助页缓存生命周期，待整改。 |

此次只修改字体配置、字号选择和交付流程，以上问题仍然存在。
