# 收集树枝时的树苗提示

《不真实的世界》Windows 3.89.1，Steam Build 26139145。磁盘 `urw.exe` 的 SHA-256 为 `c6ed73642c1b1cb1f86b818c7586224398c2f0554f6114ced31bc40ff071806d`。以下均为原生 VA。

截图中的 `That's only a spruce sapling and doesn't provide proper branches.` 对应“那只是一株云杉树苗，无法提供合用的树枝。”

## 原生路径和修正

1. `0051F970` 在 `0051FAE9` 调用 `004192D0`。非零分支经 `0051FAF6 → 00407730` 取树名。`004077A2` 先取普通地形名。树苗分支在 `00407807 → 004D4140` 取最后一个词，`0040782C..00407843` 追加 `0058D524` 的 ` sapling`。完整反编译见本地 `build/analysis/work-titles-20261221/inputs.c` 和 `build/analysis/snow-terrain-base-20261204.c`。
2. `0051FAFD → 004D4020` 将名称转为小写。`0051FB02` 直接压入返回指针，`0051FB09` 压入 `005AE260` 的原模板，`0051FB0F → 004010D0` 写入 `EBP-470h`，`0051FD06 → 004F6510` 发送。模板沿用 [3.89.1 地址映射](20261110-windows-3891-resources.md) 和词库键 `format.005ae250`，保留开头的 `!` 控制标记。
3. 原适配器在格式化时把整个 `spruce sapling` 作为 `terrain` 词查找，丢失了小写转换前已绑定的树种和后缀。[格式参数](../../modules/adapter/windows_message_formats.inc) 改用 `Kind::bound` 消费该返回值。剥树皮的 `005189BC → 005189C3 → 005189D6`、`00518A0B → 00518A12 → 00518A25` 和踢树的 `00532609 → 00532610 → 00532622` 也直接传递同一组函数的返回值，一并修正。普通地形仍按 `004076C0` 选中的名称翻译。
4. [即时消息](../../modules/adapter/windows_message_geography.inc) 和 [消息历史](../../modules/adapter/windows_message_history.inc) 共用 `sapling_name`。历史读取器按现有 `tree` 词表和原生后缀登记完整地形名，只在地形参数中使用。原生记录保留英文，无需查询当前地图。本次沿用已有词库，未改动采集、树木状态、输入、排版或绘制。

## 既有 UI 所有权问题

下列问题均待整改，本次没有改动这些实现。

| 文件和位置 | 影响 |
| --- | --- |
| `modules/adapter/native_message_flow.cpp:238,253` | `snapshot` 和 `paint` 复制并重绘消息记录，影响原生消息缓存与重绘。 |
| `modules/adapter/native_component_binding.cpp:139,166` | 记录并重演解析步骤，影响原生段落构建。 |
| `modules/adapter/native_renderer_component_binding.cpp:47,490,583,612` | 保存、复制及恢复子组件集合，影响 HUD 缓存生命周期。 |
| `modules/adapter/native_targets.cpp:390,545` | 替换并放大原生表面，影响原生绘制目标。高清文字目标接口仍待确认。 |

## 编译与发布

根目录 `build.ps1 -Toolchain MinGW -Module adapter -Publish` 的请求为 `8444cdd7e44343c1a762b1101cf64358`，批次为 `2ffbb017078c4e04aa7f2b91fa0718e9`。已读取请求回执及批次日志，增量编译和链接成功。未修改的文件中仍有函数指针转换、extern 初始化、缩进与未使用函数警告。

发布事务 `de7179ea7f7f4b4ba0ec197178b1f279` 更新正式 `package/modules/urwcn_adapter.dll`、构建时间和发布清单。旧件按原路径保存在 `回收/20261223-141418-de7179ea7f7f4b4ba0ec197178b1f279/package/`。随后独立词库批次 `9ef37e255f324bc0bf200c36af239f11` 更新清单，保留了本次模块。构建件、正式件和该清单中的模块 SHA-256 均为 `55ecef908ad1a3d4218782cd29c5835c81d3d1aba35a9b3c0ee9490c491dbb12`。

发布前未发现游戏进程，未请求热加载。仅作静态查阅和交付编译，未启动游戏或运行测试，未实机验收。
