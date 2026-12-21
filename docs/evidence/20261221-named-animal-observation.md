# 地图观察中带中文名字的动物

依据为《不真实的世界》Windows 3.89.1 [Build 26139145](../../profiles/urw-3.89.1-steam-26139145.json) 的磁盘 PE、已有反编译、游戏资源和用户截图。下文为静态分析，地址采用 PE 虚拟地址。

## 同一描述的两种显示方式

- `507E28` 调用 `4ADCA0`，`507E3A` 以 `%s` 把返回值写入 `EBP-474h`。逐项列出时，`507F99 → 4F6F70 → 4F6510` 原样传递该描述。单独查看时，`507F42` 用 `#You see %s %s.` 组合该描述及 `here/there`，随后 `507F50 → 4F6510`。实际格式串位于 `005AC520`，沿用旧版词库标识 `005ac510`。
- `4AE325` 调用 `4AD4F0(flags=4)`。已命名分支在 `4ADAFF` 把描述和原记录 `+30h` 的名字填入 `%s called %s`。`4AE32E` 将结果交给 `562300`，`4AE33A` 完成前置状态的列表连接。控制状态取自[原生分支表](20261204-creature-profile-branches.tsv)，其中 `4AE1A7` 载入 `COMP_CONTROL:LEASHED`，`4AE1AC` 调用 `561B00`。`4AE38E` 用 `(%s)` 包住控制内容，`4AE39E` 追加到词流。
- `4AE3B2 → 50EB40` 的 `[EBP+0Ch]` 为 `-1`。`50EEA6..50EEDA` 在后继词非空且不以句点开头时追加空格，`50EEE3..50EF44` 将文字合入 `065BB650`，`4AE3C0` 起复制到返回缓冲。此处构造英文描述，不绘制段落。
- `windows_creation.inc::creation_word_space` 原先也会对这次调用中的 UTF-8 专名跳过空格，导致名字和括号相连。`windows_message_values.inc::Kind::profile` 对照实际返回值时发现差异，整条消息按既有授权显示原文。现在仅对 3.89.1 此次未被挂接的直接调用，依据 `50EB40` 的返回地址 `4AE3B7` 保留原生空格。完整原文对照仍然生效。

## 中文和历史记录

`windows_message_values.inc` 在 `4AE325` 使用物种和原名独立的格式。`windows_message_value_chains.inc` 在 `4AE39E` 保留英语原文的词间空格，中文全角括号紧跟名字。`windows_message_formats.inc` 将位置实参放在描述前，保留原有颜色标记和原生参数。按词库推导，两条消息分别为 `公牛“公牛2”（已拴上牵绳）` 和 `你看到那里有公牛“公牛1”（已拴上牵绳）。`。

`windows_message_history.inc::observed_creature` 只在地点观察的单件和逐项描述中接受已登记的 NPC 词值和明确的单个控制状态。原[命名调用](20261111-animal-commands-native.asm)在 `54321A` 传入 15 字节上限。截图中的名字占 7 字节，紧跟的 `(leashed)` 占 9 字节，合计已超过该上限。旧日志中无空格的形式还要求名字最后一词含 UTF-8。连同状态仍可作为输入名字的短记录存在歧义，不据此拆改专名。不读当前角色来推断旧记录，不改写日志。多重状态和任意自定义名字的旧记录不能据此认定全部可还原。

## 既有待整改项

- `modules/adapter/native_component_binding.cpp:139–202` 的 `observe_parser/restore_native_builder` 保存并重演词流，影响原生段落构建的所有权，待整改。
- `modules/adapter/native_message_flow.cpp:238,253` 的 `snapshot/paint` 保存消息页并重绘，影响原生消息面板的缓存和重绘，待整改。
- `modules/adapter/native_targets.cpp:390,545` 的 `replace_surface/promote` 替换并缩放已有表面，影响 HUD 与父缓存的所有权，原生高清文字目标仍待确认。本次未修改上述机制。
- `modules/adapter/native_renderer_component_binding.cpp:47,583,612` 保留并序列化组件列表，影响 HUD 的缓存所有权，待整改。

## 编译和正式发布

2026 年 12 月 21 日通过根目录 `build.ps1 -Toolchain MinGW -Module adapter,catalog -Publish` 提交请求 `5e7d03c0972a4711af6c2836627c5772`，批次 `471d0acb58d54ccab23047eb5b063bfb`。已读队列结果、批次日志及发布回执。增量编译成功，有既有的函数指针转换、extern 定义、缩进及未使用函数警告。

事务 `f95e4f286abe442fb4d7c2591ec01f7b` 更新了正式适配模块、消息词库及清单。适配模块及词库的 SHA-256 与构建件或生成件及清单分别一致。Catalog DLL 内容未变。旧件保存在 `回收/20261221-100347-f95e4f286abe442fb4d7c2591ec01f7b/package/`。发布时未发现游戏进程，未热加载。未启动游戏、注入、模拟操作或运行测试，未验收实机画面。
