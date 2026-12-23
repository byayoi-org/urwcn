# 拖运堆叠物品：数量框停滞反馈与静态修正

2026-12-23，Windows x86《不真实的世界》。依据为玩家截图、项目内游戏反汇编和汉化源码，非本机事故记录。反馈明确没有切换语言，也没有移动、缩放窗口。下文区分普通选择的已确认缺陷与另一条独立的失效重绘缺陷。**不能由截图断定玩家的线程停在哪里、此前操作次数或此次卡死的唯一原因。**

## 截图对应的普通路径

- [拖运调用点](20261110-inventory-callers.tsv#L26) `458365 → 455060`。截图为 a 行高亮、共 24、仍显示全部／指定数量／数字按钮，不是已进入数字编辑器的画面。
- [数量调用](20261112-quantity-native.asm#L864) `45729A..4572A7` 以原堆叠数为 ECX、EDX 为零，进入 `4FBD80`，不是带最小值的 `4FC1D0`。`4FBDC8` 保存全屏 `askcount`；`4FBF56` 调用 `4D1120`。原代码按行取动作，处理 Enter、Esc、Space、1–9；`4FC0C8/4FC0D2` 恢复并释放背景，`4572B7` 等处理结果。没有证据表明数量 24、同名堆叠或某一按键本身造成死循环。
- 普通多选继续及取消数量均可经 `4573F0..457418` 回到 `4555F0`，没有退出列表或恢复 FIRST。没有发现这条路径上汉化会持续截获普通按键或鼠标的证据。截图也不能区分等待输入、处理事件迟滞与进程实际挂起。

## 普通操作就会累积的记录

1. 列表 `4561E8`、普通数量 `4FBF56`、限量数量 `4FC390` 共用 `4D1120`。除 `4D1165` 的复用分支外，`4D1189` 整面保存菜单工作表面；`4D1207/4D1522 → 50DBB0` 局部恢复同一表面。对应 [原生区域边界](20261020-cache-region-native-source.md) 和 `native_ui_cache_owners.cpp::copies` 的返回 RVA `D118F / 10DBE9`。不是每次鼠标移动都创建新表面。
2. 旧 `native_ui_scene.cpp::cache_saved` 把工作表面保存当作新的父页，复制容器并把新活动层挂到它下面。`cache_restored` 的局部恢复只登记区域，不退回父层。此时打开数量框保存的 `askcount` 仍指向这层列表。全屏恢复 `askcount` 后，释放命名槽不会解除活动容器的父引用。再次进入列表等待，就能继续留下更早的列表层。`retire_unused` 对每层父引用和区域反复在线性容器中查找，随保留层数增加，单次清理可呈平方增长。这是静态复杂度判断，不是实测耗时。
3. `windows_inventory.inc::consume_source` 已在原 CALL 内提供完整显示文本。旧 `native_component_binding.cpp::construct / finish_event` 还以变化的菜单句柄和动作建立 ActionButton、重复准备文字、回查动作行、捕获菜单。`native_component_model.cpp` 的来源索引与场景副本可继续持有旧菜单。`4CFBD4..4CFCE5` 显示 `4CFAF0` 直接写动作、几何和命中标识，不会将此标签传给 `4CF990`。
4. 修改 `module.cpp`、`native_ui_cache_owners.{h,cpp}` 和 `native_parent_cache_language.inc`：用既有 CALL token 识别三处输入等待，仅在这些等待内让游戏独自管理菜单工作表面的保存与局部恢复，不再登记为 Mod 父页和区域。原 SDL 复制、命名背景和其他菜单不变。`windows_inventory.inc` 在已确认的列表和数量绘制调用借用完整文本，用既有原生所有者作用域排除第二次构造；英文含 UTF-8 的原名仍按原编码接口处理。未新增超时、替代输入、强制退出或物品操作。

## 独立的失效重绘缺陷（不据此解释本次反馈）

- 列表 `455773..455794` 创建空标题、类型 100 的菜单并直接画按钮，不走 `4CFFB0` 的菜单提交；即使调用，`4D001E → 4D03FD` 也跳过 `4D03F3`。参见[按钮生命周期](20261111-confirmation-buttons-fix.md)。旧失效重建却向 `saved_menu` 索取该菜单；无对应祖先时会沿父链走到不存在的修订并解引用无效迭代器，可能失去响应。这里已去掉该查询，不是给通用遍历补造默认值。
- `4561ED/4561EF` 将实际选择保存到物品正文 ESP `+1Ch`，自动选择由 `45604C` 一带写入；`4571D5/45721B` 使用它。数量框父页正文 ESP 为数量 EBP `+10h`，与预览 `6EA934` 不同。恢复按原 `4571FC..45721B` 走当前格式的高亮；F1 用普通样式。`45507E/455086` 保存动词于正文 `+48h`，不是 `+4Ch`；重建恢复该写入及 `4558E1/4558E6` 的物品行上限。取消确认 `4568C8 → 4FBB10` 前已恢复 FIRST，不再查物品菜单。
- `src/loader/hook_host.cpp::urwcn_before_route` 在 After 前替换返回地址，不能据此直接匹配仍在等待的调用点。当前按 token 区分菜单等待与 getst。原 `4FBDC3` 立即数和恢复时 ECX 给出 `askcount` 名称。构造“更多”时复用同一数量构造帧，使 `4FBFE3` 使用 `4FBE69` 初始化的局部变量；不再次读输入或提交数量。真实编辑帧按 `50F5C5` 重新取得背景和光标，继续 `50F6A0`。详见[父页记录](20261110-parent-cache-language-reconstruction.md)。

## 仍待整改的所有权边界

以下文件位于 `modules/adapter/`；本轮只收窄上述路径，不代表其他界面已符合原生 UI 所有权要求。

- `native_ui_scene.cpp::cache_saved / saved_menu`、`native_menu_model.cpp::snapshot`：其他界面仍保留场景、菜单快照和父链查找；影响缓存寿命及缺少菜单时的遍历。`native_component_binding.cpp::finish_event` 其他动作仍有不按行数终止的查找。待按各自原生所有者整改。
- `native_parent_cache_language.inc::inventory_page / quantity_parent`、`native_hud_language.inc::rebuild`、`native_conversation_language.inc::rebuild`：旧框架仍由 Mod 协调父背景、页面重建和显示时机，影响原生缓存与重绘所有权，待整改。
- `windows_inventory.inc::native_text_limit` 仍由 Mod 截断超宽标签；`native_targets.cpp::output_scale / replace_surface / promote` 仍涉及原生目标替换，部分真实输出密度接口待确认。截断和目标生命周期待整改，不能据编译成功声称高清或布局验收。

## 交付范围

- 源码：Windows adapter。仅静态审读；没有启动游戏、注入、模拟操作、运行测试或执行生成物。
- 编译：`.\build.ps1 -Toolchain MinGW -Module adapter -Publish`。已读取请求 `9f66fb29bd62437ea7d109c79cff5e74` 的结果 JSON 和批次 `41f9ba9a144d47bd84504ae6f8b0a4c5` 的日志，构建成功，有编译警告。该批次使用发布当时的工作树，包含并行任务的改动；本次 Git 提交只收录物品、数量窗口相关修正，共用命名槽查找已由 `37ba34e` 提交。
- 正式发布：事务 `639ee8e45f854a5f9a95cd7ff867e94a` 成功，更新 `package/modules/urwcn_adapter.dll` 与 `package/release.json`。正式 DLL 的 SHA-256 为 `12e5cd4297baf6dfa1b28427d2bf3764658d87a410de5b061f708808237c193b`。未请求运行中加载，不涉及玩家电脑。
- 本批替换前的 DLL 和清单保留在 `回收/20261223-211124-639ee8e45f854a5f9a95cd7ff867e94a/package/`。撤销本批时按发布流程成对恢复并保留后续改动。前一批正式文件已包含独立重绘修改，本批回收件不代表本次排查开始前的全部源码状态。
