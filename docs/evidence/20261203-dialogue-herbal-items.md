# 草药委托中的物品名称

只读反编译 `build/analysis/conversation-20261111/operand-closure/00547780.c` 和原指令确认，`547780` 两次调用 `452640` 生成实际委托物品，分别复制到两个原生局部缓冲；`547BC5` 的请求句和 `54815A` 附近的完成感谢句消费这些缓冲。两句先前都用通用 `t`，同一个英文词可能被识别为动作或地名；现改为物品 `i`。原物品、数量、任务选择和奖励不变。

同一函数实际选择的四种草药配方名称已作为完整固定对话词值登记；配方选择与业务保持原生。静态依据为 `build/analysis/windows-3891-native-full.asm` 及上述反编译；未启动游戏、注入、模拟操作、运行测试、编写测试或断言。既有对话重建、UI 所有权与高清目标待确认事项仍见 `20261111-conversation-all-text.md`。

正式编译发布：请求 `772efe09d33b4d76806fa96b4e9033e1`，批次 `50ae38414dd34c32a0bf0b14d3bf05f7`，事务 `db55336853f44358a1b83b529eb8b1e0`，旧文件归档 `回收/20261203-194057-db55336853f44358a1b83b529eb8b1e0`。正式 adapter 与构建文件 SHA-256 均为 `f1102c637c55ab1c2843c792d03eeb94681edcb78df7b31287c5ebd1e984f1cd`，正式词库与源词库均为 `17b860eeff8c287a93c9bc572a58bfc99429188a9b67ca4e0bfd824235aedf70`。编译有既存警告；未请求运行中加载。

## 2027-01-01 草药份量漏译

截图中“你是个好人。”来自选项回复，后面的请求是另一条完整台词。原先将整个 `30 fistfuls of dog pipe leaves` 当作单个物品参数，触发了 `windows_conversation_sources.inc::parse_uncached` 对 `{0} of {1}` 的歧义处理：`4527FC`（容器）和 `4529CC`（份量）使用相同的英文格式，无法区分时整句按原文显示。

静态核对 Windows 3.89.1 的 `urw.exe`：`547A94 → 43A070` 选择[叶或花产物](20261203-history-seasonal-herb.md)，`547B6B` 和 `547B97` 各调用一次 `452640`。两次都使用原生[份量词](20261203-trade-quantity-branches.tsv)和物品名，只有前者经 `452A88` 加入数量。截图对应 `flora_newherbs.txt` 中 Dog pipe 的 `[LEAF_VOLUME:fistful]`。

在 `conversation.zh-CN.json` 和对应句式表、词库中单独登记这两条[完整句式](20261204-quest-sentence-format-sources.tsv)的份量形式。请求（`547BC5`，标志 9）分开读取数量、量词和物品名，致谢（`5481DA`，标志 8）只读取量词和物品名。更具体的台词先于单物品句式匹配，复用原有 `grammar` 和 `item` 词值。未改通用容器判定、任务记录、对话排版或重绘；既有 UI 所有权待整改项见[对话接入记录](20261111-conversation-all-text.md)。

统一队列请求 `f0995ea718c547a49bcbf8e16a152416`、批次 `a5b05943ee66426181f1804f3c603659` 的 Adapter、Catalog 增量构建成功。已读取结果、批次日志和发布回执。事务 `3b7a9fa2a0c0490d8fddcbcd6080ae7c` 更新了正式 Adapter、消息词库及清单，旧三件在 `回收/20270101-195718-3b7a9fa2a0c0490d8fddcbcd6080ae7c/package/`。正式 DLL、词库的 SHA-256 分别与构建件、源词库及发布清单一致。发布时未发现游戏进程，未请求热加载，未启动游戏或运行测试。
