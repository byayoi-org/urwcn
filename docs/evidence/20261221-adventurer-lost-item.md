# 冒险者失物委托的对话与任务日志

《不真实的世界》Windows x86 3.89.1（Steam Build 26139145）。地址为原生 VA。

## 同一段正文为何在两处漏译

玩家答应寻物时，`005BE768` 的选项先给出一句即时答复，随后进入 `TALKLINE 6`。游戏将下列三次格式化的结果先后写入 `0A821504`。第一段自带尾空格，第三段自带首空格。控制字段 `0A8216E4` 为 `[accept] [info]`。可对照[任务生成函数](20261110-hud-map-decompiled.c#L13310)、[字符串与调用点](20261110-hud-map-source-references.tsv#L2771)和[选项记录](20261204-quest-option-format-sources.tsv#L20)。

| 原生调用 | 格式串 | 参数 |
| --- | --- | --- |
| `54E80F` | `5BE898` | `54E7F6..54E7FA` 将同一物品名压栈两次。两个位置共用物品参数 `{0}`。 |
| `54E847` | `5BE914` | `54E834` 读取奖励记录偏移 `+1` 的描述。技能来自 [549907](20261111-conversation-producer-closure.c#L3120)，藏宝地区来自 [54907F](20261111-conversation-producer-closure.c#L2589)。 |
| `54E88F` | `5BE948` | `54E870` 读取遇袭时的动物描述，作为足迹所属动物。 |

原句式 `iit` 要求把报酬和足迹两句一起解析为一个文本参数。原有两条分句规则都不能单独消费这个参数。现按[奖励生成分支](20261111-conversation-producer-operands.tsv#L819)分别登记完整句式 `ijc` 和 `igc`，依次解析物品、技能或地区、动物。原文重复的物品由已有的 `windows_conversation_sources.inc::match` 匹配，译文第二次用“它”指代。接取和追问选项去掉不适用的量词“只”，同一任务的 shelter 统一为“棚屋”。

实时对白由 `53A813 → 5339B0` 送入原生对话，任务日志由 [55825B / 5584C7](20261211-quest-journal-body.md) 读取保存的整段正文。两处沿用共用对话语法。仅修改句式和词库，未改动英文记录、任务状态、选项命令、奖励选择、排版、绘制或缓存代码。

## 既有待整改项

- `modules/adapter/native_conversation_language.inc:121,152` 的 `accepted/rebuild` 保存并重演双方段落，影响原生对话页面的重建与缓存所有权，待整改。菜单、消息和侧栏的相关边界见[既有审查记录](20261111-conversation-all-text.md#L69)。
- `modules/adapter/native_targets.cpp:390,545` 的 `replace_surface/promote` 替换和放大已有表面，影响 HUD 与父缓存的所有权，原生高清目标仍待确认。
- `modules/adapter/native_renderer_component_binding.cpp:42–47,583,612` 的 `Owner.children` 保存及恢复历史组件，影响 HUD 和法术等界面的缓存所有权，待整改。

## 编译与正式发布

- 通过根目录 `build.ps1 -Toolchain MinGW -Module adapter,catalog -Publish` 提交请求 `28303a7f79cc4ca1b66f088580af44d5`，批次 `d58f60ba38264309846a492853bac8af`。已读取结果、日志及发布回执。增量编译成功，有既有编译警告。
- 事务 `7a2b95cc00484fd4b2726df6a012af0b` 发布了适配模块、消息词库、构建时间和发布清单。队列一并同步了仓库中已有的“偷鸟贼”法术译文到正式主菜单词库。Catalog DLL 内容未变。适配模块和两份词库的 SHA-256 与该批清单一致。
- 五个旧文件已按原路径归档至 `回收/20261221-100203-7a2b95cc00484fd4b2726df6a012af0b/package/`。发布时未发现游戏进程，未热加载。未启动游戏、注入、模拟操作或运行测试。
