# 地窖建成后闪退：静态排查与工作窗修正（2026-12-23）

**已修正共用工作进度窗的背景查找与生命周期问题，未确认该玩家的异常指令。** 反馈只有“建好地窖后突然闪退”，不能等同于已经看到完工消息。背景查找在写入地窖和发送完工消息**之前**。若同一次施工已显示完工句，便不能把随后发生的闪退归到这次关窗时的查找上。另一个问题是每次正常的局部恢复都可留下不必要的整页引用，并不要求背景丢失。

## 对照范围

- 以《不真实的世界》[Windows x86 3.89.1，Steam Build 26139145](../../profiles/urw-3.89.1-steam-26139145.json) 为静态对照。原程序 SHA-256：`c6ed73642c1b1cb1f86b818c7586224398c2f0554f6114ced31bc40ff071806d`。下文游戏地址为十六进制 VA，基址 `00400000`；源码挂接点为 RVA。
- 分别核对了两份 Windows Adapter 的磁盘指令。SHA-256：`b967701259fcb8cb4f2817c26b454e899d7c9bd9e7de8103307c1d27f630c6cf`（2026.12.22.23）和 `07207a68267e7e3c0c04eb0e54be20bb98d826501f5f44baa1ef629e4bfd1020`（2026.12.23.20）。这不是玩家的安装版本或异常记录。

## 原生顺序

1. 原版 `biy_glossary.txt:94–98` 的 `.Cellar.` 属于 `*BUILDING*`，材料为 6 根细树干、6 块木板、10 块石头，工具为铲子。[地形表](settlement-terrain-name-atoms.tsv#L12)记录 `Cellar` 为十进制 81（`51h`）。普通建造及续建分别从 `563F10` 和 `5642E5` 调用 `501CB0`。
2. `5027E9 → 4076C0` 取地形英文名，`5027F0 → 46B760` 进入材料流程。`5028B8` 压入的是 [BUILDING](20261221-work-progress-titles.tsv#L135)，`5028BD → 488840` 推进工作。进度窗路径在 `488F2E` 取 `0059CBCC = "spend"`，`488F62 → 50C540` 保存背景，`488FC8` 显示标题。
3. 正常关窗依次执行 `48A19A → 50C690` 恢复、`48A1A4 → 50C4C0` 释放、`48A1C1 → 499BE0` 与 `48A1C6 → 503290` 刷新，`48A1E6` 返回成功。中止走另一对恢复、释放调用 `48A21C / 48A226`。此处 `5035C2 → 4F9200` 返回于 `4F95F5`，不顺序进入重复动作栏 `4F9600`。
4. `5028D9 / 5028DB` 检查工作返回值。成功路径经 `502A1D / 502A25` 结算材料，`502A3F → 445FD0` 清除未完工状态，`502A47 → 48D980` 写入地形，`502A68 → 461990` 处理工具消耗。条件分支 `461C9F → 44EE10` 可经 `44F04C / 44F055` 产生工具柄折断或工具损坏提示；不能由配方要求铲子推断玩家的铲子已坏。
5. `502A76..502A85` 仅在编号 `29h` 时换句。地窖传给 `4F6510` 的是 `005AB458 = "+Ok. You finish the current building job."`，没有物品名、地形名占位符或声音字段。[即时提示](../../catalog/zh-CN/messages.tsv#L1064)与[历史正文](../../catalog/zh-CN/messages.tsv#L98670)均已有译文“好了，你完成了当前的建造工作。”。
6. `502A90 → 4076C0` 再取英文地形名。[地形调用登记](../../modules/adapter/windows_message_geography.inc#L107)及[处理函数](../../modules/adapter/windows_message_geography.inc#L293)读取 EAX 指向的原文、登记显示来源，不用中文替换 EAX。`502AAB` 的回跳目标 `502AA0` 在五字节 CALL 之外。随后查找 `" wall"` 与 `" corner"`，均不匹配 `Cellar`。`502AF3 → 40A8C0` 检查所在环境，按结果调用 `55CCA0(26h)` 更新任务计数；`502B06` 的 `1Fh` 分支不适用，`502B38` 返回成功。未发现此处存在与[购买动物名单](20261211-animal-purchase-crash-analysis.txt)相同的跳回补丁中段问题。

## 对完工后分支的复查

- 菜单建造入口之一为 `57D70F → 447B00`，经 `448764 → 522150 → 52225C → 446980 → 446DBB → 5002B0`。`5008C7` 调用动作分发后，`5008D6` 取回菜单选择。原版地窖键 C 在 `446DDB → 446E57 → 446E71` 返回，走 `522261 → 448769 → 448819 → 44883B`，经 `57D714 / 57DC78 / 57E096` 回到 `580D5B`。
- 主循环继续时 `580DC0 → 580AE3`，按原状态在 `580B95` 更新 HUD、`580C8A` 刷新地图。`499E97 / 499EBB → 497180` 为图块绘制，不是自动取完整地面说明 `494BC0`。下一轮输入前 `580D56 → 57CC80` 中的 `57D00A → 4F9600` 才有重复动作栏。建造分支 `4F9717 → 4076C0` 取地形名，[汉化](../../modules/adapter/windows_hud_map_text.inc#L206)按 `terrain` 绑定。`4F9869` 的 `[esp+20h]` 与 `4F98E9` 两次压栈后的 `[esp+28h]` 指向同一文本，未发现 `4F98F1` 缺绑定。
- [消息处理](../../modules/adapter/windows_messages.inc)在 `4F65E8` 按本次 EBP 记录来源，后续 `4F67C3 / 4F6A45` 消费。完工句不含声音字段，未进入译文中查找声音结束符的分支。工具损坏经 `44F055 → 4FDCB0 → 4FDD03 → 4F6510`，玩家的两条损坏模板中英文都带一个 `<item>`；`44F0D3 → 4F5B00` 是单独的继续提示，不等同于完工消息分页。

## 修正一：按原生命名表查找背景

[原生汇编](20261019-retired-background-native-disassembly.txt#L183)中，`50C697` 从 `0A5C1AC0` 开始，`50C6CB` 相等才跳到 `50C6DD`。否则每次加 `64h`，到 `0A5C1C50` 即在 `50C6D9..50C6DC` 返回。这是 **4 个各 100 字节的名称**。未命中时原生不取表面、不恢复其他槽。

旧版汉化 [spend_restore / spend_abort_restore](../../modules/adapter/native_parent_cache_language.inc#L120) 在原生调用前进入 `restore_hud_named → restore_named_parent`，**先**调用 `named_slot`，然后才查询语言版本。因此查找本身不要求切换过语言。旧函数从 RVA `A1C1AC0` 开始，每次递增 100 字节，只在 `strcmp` 相等时停止。四项均不相等时，第五次比较的起点已在表外；若误匹配，返回的也不是有效命名槽。

磁盘 DLL 首选地址：两份文件分别在 `6A8FCB34 / 6A8FC8F4` 调用 `6A8C3680`。两版均在 `6A8C36F4` 调用 `strcmp`，不等时 `6A8C36FD / 6A8C3700` 推进地址及下标。`6A8C3703` 检查的是构建适配标记，不是槽数；`6A8C3723` 返回下标加 2。

改为共用 [find_named](../../modules/adapter/native_ui_cache_owners.cpp#L133)，原生四槽按序比较，[仅对实际命中槽查询语言](../../modules/adapter/native_parent_cache_language.inc#L178)。数量窗口和对话等待处的旧查找也已替换。没有指定替代槽、补造缓存、跳过原生恢复调用或追加重试。另在 `identify` 中按名称是否仍在用识别复制归属：`50C5EB..50C5FE` 写名先于 `50C66E` 保存，`50C51A` 清名先于 `50C526` 释放，释放后的非零指针不再被当成缓存所有者。

这条带窗路径已经先保存了同名背景。原生 `50C540` 有同名替换、四槽全满时重用第零槽的行为，但没有证据证明玩家施工期间 `spend` 被清除或覆盖。过去[已退役背景指针残留](20261019-retired-background-crash-fix.md)也不证明这名玩家缺少 `spend`。

## 修正二：工作窗局部恢复不再累积整页父链

`488F42` 将工作栈内矩形地址传给保存函数，`50C67A` 登记该地址；`50C6F5..50C70B` 用它同时作源、目标矩形。不是无源矩形的整页恢复。

旧版在每次 `cache_saved` 时复制当前容器、快照菜单和消息，并使新活动容器的 parent 指向冻结版本。局部 `cache_restored` 不会像整页恢复那样切回冻结版本，而是又插入指向它的区域记录。`cache_retired` 删除槽位关联后，`retire_unused` 仍从活动容器经 parent 和区域找到冻结版本。同一背景连续执行工作、其间没有别的整页切换时，每次多保留一层；这是可以从代码推出的引用关系，不是玩家内存用量的实测值。

现在 [cache_saved](../../modules/adapter/native_ui_scene.cpp#L359) 对原生 `spend` 只借用已有版本，保留切换语言所需的背景、语言版本及原有交接字段。首次写入沿用 `make_writable`，继承原 parent，不增加父层。[before_blit](../../modules/adapter/native_ui_cache_owners.cpp#L155) 不再为这个局部恢复登记区域；`native_targets.cpp:229–236` 仍执行同一次复制，矩形和释放时点不变。清名时按原生事件解除借用。未改变业务动作、地形、提示词条、挂接编号、ABI 或交接格式；不清扫旧版已有的历史引用。

## 既有 UI 所有权问题（均待整改）

- `modules/adapter/native_parent_cache_language.inc::restore_named_parent` 在语言变化时主动恢复、重建父界面并另存背景；[旧记录](20261110-parent-cache-language-reconstruction.md#L146)的“独立 revision”不代表符合原生缓存所有权。与 `native_conversation_language.inc:152` 的重建路径一并待整改。
- 其他界面的 `modules/adapter/native_ui_scene.cpp::freeze_parent / cache_restored` 仍持有父版本及局部恢复区域的来源。另见 `native_menu_model.cpp:112`、`native_message_flow.cpp:238,253` 的菜单与消息快照、消息重绘。影响缓存生命周期，不能据此认定该玩家发生内存耗尽。
- `modules/adapter/native_targets.cpp:397,553,589` 替换表面、纹理和 HUD 目标，影响原生资源生命周期。原生高清文字目标接口仍待确认；另见[共用工作窗口审查](20261221-climbing-work-progress.md#L33)。

## Windows 交付

- 使用根目录 `./build.ps1 -Toolchain MinGW -Module adapter -Publish`，请求 `bc782788c6504d369e9b2f190e50665e`，批次 `340cfca34e8b4e24a6b842a6041e6691`。已读取结果 JSON 与批次日志。增量编译、链接成功，有编译警告。本次编译的是共享工作区的 Adapter，包含工作区已有的其他修改。
- 发布事务 `4f7ab34c3d184cefb81f983fb4ca99a4`，构建小时 `2026.12.23.21`。构建件、正式 `package/modules/urwcn_adapter.dll` 和 `package/release.json` 所列 SHA-256 一致：`84338eb56598bd29639f8d1fce3165b923ec8a05027f1212971753407c10b258`。该 DLL 的 `6AAF070F..6AAF077D` 仅比较 RVA `A1C1AC0 / A1C1B24 / A1C1B88 / A1C1BEC`；`6AAF7A4D` 在保存时区分工作背景。
- 旧 DLL、清单及构建小时保存在 `回收/20261223-210708-4f7ab34c3d184cefb81f983fb4ca99a4/package/`，按原相对路径可回到本批次之前的交付。发布时无游戏进程，未热加载。未启动游戏、注入、模拟操作或执行测试，未重新打包外发压缩包。
