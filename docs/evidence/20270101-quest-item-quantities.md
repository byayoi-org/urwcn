# 任务对话中的数量、量词和奖励物品

静态核对 Windows 3.89.1 的 `urw.exe`（SHA-256 `c6ed73642c1b1cb1f86b818c7586224398c2f0554f6114ced31bc40ff071806d`）、[任务分派](20261020-quest-title-sources.md)、[台词格式](20261204-quest-sentence-format-sources.tsv)和[选项格式](20261204-quest-option-format-sources.tsv)。下列地址为原生 VA。

## 任务生成和追问

- 任务生成区间 `547780..5574B0` 内直接调用 `452640` 的四处为 `547B6B/547B97`（[草药委托和致谢](20261203-dialogue-herbal-items.md)）与 `549E0A/549E2F`（刀箭委托）。后者在 `549E20/549E44` 把原生复数箭名或单件刀名分别写为 `%d of those %s`、`one %s`，再用于 `54A117/54A132` 请求和 `54A309` 追问。
- `windows_conversation_sources.inc::matched_domain` 只在这两条数量短语和两条单刀完整台词中，按[基础名称](20261204-quest-gear-base-candidates.tsv)及[品质](20261204-quest-item-quality-tables.tsv)匹配五种箭的复数名和八种刀名，分别用“支”“把”。仅识别原名、`fine` 及对应的 `superior`（箭）、`masterwork`（刀）。石刀原型的 `+8Ch` 标志含 `80h`，不在此列。即时对话、`windows_message_history.inc` 和 `windows_quest_journal.inc` 共用同一选择。任务记录不提供足以区分容器和份量的字段，不能凭任务类别或 `of` 推断，见[装备来源限制](20261203-dialogue-village-actor.md)。
- `553290` 的桑拿石、树枝和限期直接用整数，已有“块、根、天”；`5537C3/5537D6` 等报酬句和 `539631/5396CD` 的松鼠皮估价已有“张”。失物、偷鸟等任务使用名称而非上述数量构词，未改这些台词。

## 领取奖励和交付

- `547D36..547DC5` 将[四种草药配方](20261204-herbal-quest-blends.tsv)之一经 `[ebp-30h]` 传给 `547DCF → 4BC0A0`。物品类别 7、编号 `1B4h`，`4BC14A` 写入实际名称，`4BC12D` 将 `+A6h` 设为 3（`bunch/bunches`）。`547DE5 → 4C0AC0` 保存、`547DEA` 写入奖励。原来的 `conversation.form` 词条不参与物品名查询，`item` 仅有万灵；本次补齐精华、森林之力、熊力及原生大小写词形，同步物品词元和对话词形。
- `5395AB → 452640` 构造奖励名，`5395BE/5395CF` 用于 `gives you %s.`。原生即时路径沿用[奖励动作来源](20261203-dialogue-reward-emote-native.md)，另在对话表登记完整的 `gives you bunch of {0}.`。另外两件奖励 `Strip of garment` 和 `Hare's paw` 已有物品词条。
- `452673` 保留原生数量至 EBX，`452867` 据此选单复数，`4529CC` 构造份量，`452A74..452A88` 仅在数量大于一且标志位允许时加数字。`windows_message_items.inc::portion_format` 只在奖励、附近交付、玩家赠送（`5395AB/53B216/53B799`）数量为 1 时补“一”，不改 `4527FC` 容器和多份数字。交付台词去掉外层强加的“件”等；`53B552..53B5A7` 只有剩余数字，译为“好！还差{0}就齐了……”。

只在原生文本构建和显示入口提供译文，未改任务物品、数量、存档、选项、输入或排版。既有待整改项：`modules/adapter/native_conversation_language.inc:5–13,121–140,178–179` 的 `Paragraph/Source` 按发言人保留对话，切换语言时主动重建，涉及原生缓存与重绘所有权；仅剩文本时也无法还原全部物品来源。本次未扩展该机制，原生高清目标边界仍待确认。

## 编译与正式发布

统一队列请求 `aa628a7e3d2641ef9f028ab65a315a62`，批次 `c078ce1b11cd441d9911e7d9a72be403`。已读取对应结果 JSON、完整批次日志及发布回执。Windows MinGW 增量编译 Adapter、Catalog 成功，日志有既有警告。事务 `1c64f9d9ea6f4fd49848c504ad122dae` 已更新正式 Adapter、消息词库、构建小时和发布清单。正式 DLL、词库的 SHA-256 分别为 `d428ca686c918bb5b5b3cf65f2d87e561db863b08dd96d6f7859c7b7db6a8da9`、`e8a8f6d181d23344c4a9c2410eeb0ab23b86f9634fc02e61fc022a0fb06e4f2c`，与构建件、源词库及清单一致。

旧四件按原路径归档在 `回收/20270101-200738-1c64f9d9ea6f4fd49848c504ad122dae/package/`，可按该批次成组恢复。提交时未发现目标游戏进程，未请求热加载；未启动游戏或运行测试。
