# 背包、地面列表与拾取、丢弃提示的数量和量词

静态依据：Windows 3.89.1 的 `urw.exe`（SHA-256 `c6ed73642c1b1cb1f86b818c7586224398c2f0554f6114ced31bc40ff071806d`），[背包入口](20261110-inventory-all-text.md)、[数量询问](20261112-quantity-all-text.md)、[七组量词](20261203-trade-item-noun-sites.tsv)和已有消息记录。下列地址为原生 VA。

## 列表与提示

- 背包 `458E64`、地面拾取 `44CCBC/44CDB6`、放下 `45808A`、搬运 `458365` 共用 `455060 → 455814 → 454160`。地面 `452E50` 和背包 `452FB0` 将数量写入行的 +4 字段。`45451D → 452640` 取整行数量（EDX，`6EEDB4`）和标志 1，`454522` 复制名称；`4545CF/4545FE` 拼接行，部分选中的括号数字另来自 +8（`6EEDB8`）。`4572A7 → 4FBD80` 只传总数，不含名称。不改原行标记、部分选择数、数量询问或交互。
- `src/loader/hook_host.cpp::urwcn_before_route` 将被包装的 CALL 返回地址换成桥。不能在 `45264C` 从返回地址反推 `45451D`。由原有 `windows_inventory.inc::name_copy` 的调用前事件开立本次名称构建帧，`452640..45264C` 中间没有其他调用，入口事件直接沿用该帧，仍在原出口结束。未增改挂钩表、驻留桥或跨模块数据格式。
- `50792B → 507930` 取地面对象的实际堆数及物品名，`5079B6` 可加 fresh，`507F42/507F99` 分别显示单句或列表行。`5072DB` 的准备中物品含数量；`5072A2` 不带数字，制作中由 `5077EA` 另列数量，未重复添加。
- `44C8E6 → 44C901` 拾取、`458125 → 458140` 放下、`458A2C → 458A41` 取得、`56C599 → 56C5AE` 丢弃确认及 `4AB69A/4AB747/4B0D21` 的取物分支使用本次数量。`4B0C32` 在转移数另存 ESI 时固定传 1，不按这个参数补数量。
- `469599/4695F6` 以及 `469707/469740/46A124/46A143/46A571/46A8D1 → 562CF0 → 468660` 对应背包和附近物品的选用提示。后者由 `468740` 连接各项进入 `REQ_INV/REQ_NEARBY`，不改原生合并与物品消耗。
- `56096F` 以当次 `561B00` 来源限定选择受限、过重、尚未准备完毕、尚未制成、装载完成提示，见 `windows_message_resources.inc::inventory_quantity` 以及 `translations/messages/selected-templates.zh-CN.tsv` 第 586–598、640 行。`5608ED` 的 `<items_nonum>` 用 2 指示复数，不是两份。
- `windows_message_items.inc::display_quantity` 沿用[交易量词](20270101-trade-gift-quantities.md)。`45265A/452673` 保存标志、数量；`4529CC` 的单份补“一”，非计数复数用“若干”，实际数字只取自 `452A6B..452A88`。容器走 `4527FC`，不把容器当量词。`4529DF` 舍弃的临时英尺词不参与计数；团状物保留 `452A0A/452A1D` 的原生长度。

## 历史消息

现有 `msglog.txt` 里有 `fistful of coarse berries`、`120 fistfuls of raspberries`、`10 bunches of bear pipe leaves`、`2 balls of birch-bark strips (80 ft)`、`6 sheets of birch-bark`，既有完整句，也有单独地面行。过去通用物品词法先按容器解释 of。现以 `windows_message_history.inc` 的 k 限定完整物品字段，按原数词和七组单复数量词区分，物品主体与长度仍用原有物品词法。未改写日志、存档或内部英文名称。

记录中另有 `4 fine black grouse leathers`、`2 fine forest reindeer furs`、`81 black grouse feathers`、`2 fine rinsed black grouse-skins (being prepared)`、`4 slender spruce trunks` 等。`451AC4/451DF7 → 55EFF0` 对合成名变复数；在 `translations/generate_conversation_sources.py` 及其已展开词法和词库同步补齐骨头、肉块、羽毛、毛皮、皮革、肌腱、干肌腱、漂洗生皮及细长树干九组实际复数。

**原生 UI 所有权待整改**：`modules/adapter/windows_inventory.inc:7–20,138–150` 的 `native_text_limit/resolve_expression` 仍由 Mod 截断超宽标签，影响原生排版；`native_parent_cache_language.inc::inventory_page/quantity_parent` 仍影响父背景缓存，`native_targets.cpp::output_scale/replace_surface/promote` 仍涉及目标替换，真实高清输出密度接口尚待确认。详见[搬运数量窗口记录](20261223-haul-quantity-hang.md)。本次只处理原生文本语义，未增加截断、重排、缓存、重绘或字形路径。

## 交付记录

- 编译：`build.ps1 -Toolchain MinGW -Module adapter,catalog -Publish`，请求 `d444c87353124efcaa28270ba51c12e2`，批次 `e3c612296fa44d92b18e51b7957c2581`。已读取结果 JSON、完整批次日志和发布回执。两项目标编译成功，存在既有警告。
- 正式发布：事务 `103398447eab4741af53ba50f85b4b77` 更新 `package/modules/urwcn_adapter.dll`、`package/catalog/zh-CN/messages.tsv` 和 `package/release.json`。DLL 的 SHA-256 为 `795fbce5bb69723f8c82a8b61e232d8dc16d922f5f923eb89a47df99557aa8c1`，词库为 `cdb2a9d2f56629d95fe39e2b890e6db1ea8224bae47058814c80ac0997cb5699`，分别与构建件、源词库及清单一致。提交时未发现目标游戏进程，未请求热加载；未启动游戏、模拟操作或运行测试。
- 撤销本批：旧三件已保留于 `回收/20270101-202904-103398447eab4741af53ba50f85b4b77/package/`，可按原相对路径成组恢复。旧 DLL 和词库与上一批交易和赠送修正的发布哈希一致。
