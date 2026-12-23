# 强盗开局按 C 交谈时卡死

2026-12-22，《不真实的世界》Windows x86 3.89.1，Steam Build 26139145。原版 `urw.exe` 的 SHA-256 为 `c6ed73642c1b1cb1f86b818c7586224398c2f0554f6114ced31bc40ff071806d`。下文游戏地址是以 `400000` 为基址的十六进制 VA。

强盗在开口前就会挑选要索取的物品。旧汉化模块在这里覆盖了读取物品名的循环入口。选中非空物品名后，第一次回跳就进入跳转指令的位移字节，足以导致卡死或崩溃。本机没有这次事件的线程转储，不能确定现场的最终指令地址。

## 从按键到第一句对白

| 原生位置 | 静态依据 |
| --- | --- |
| `57D716..57D729` | C 的键值为 `43`。查表 `[57E3E8 + 23] = 0C`，再由 `[57E344 + 0C × 4]` 转入 `57D753`。 |
| `57D75A..57D75F`、`563F53..563F6B` | 命令 `1C2` 进入 `563950`。表项 `[5646DD] = 15`、`[564600] = 5640ED`，随后 `5640EF` 调用 `546200(0)`。 |
| `546E23..546E2E`、`5471F0..547214` | `4A9770` 比较角色记录偏移 `+1` 与 `14`。命中后将话题、子话题设为 `8`、`6`，转入 `546200(8)`。 |
| `54643A → 541F70`、`5421EF → 5413C0` | `541473` 的表项 `[5418E4]` 指向 `54166D`。子话题减 3 后，`541691` 的表项 `[5418F4]` 指向 `5416D8`，调用 `53E4B0`。 |
| `53E4C3 → 41C640` | 以栈参数 1 构造索要清单。返回非零后，游戏才在 `53E4D5` 生成问候，在 `53E4DC` 显示，再设置抢劫选项。 |

## 物品名的复制边界

```asm
41C8C5  E8 76 5D 03 00   call 452640
41C8CA  8B D0            mov  edx,eax
41C8CC  83 C4 04         add  esp,4
41C8CF  8B F2            mov  esi,edx
41C8D1  8A 02            mov  al,[edx]
41C8D3  42               inc  edx
41C8D4  84 C0            test al,al
41C8D6  75 F9            jne  41C8D1
41C8D8  BF E8 CE 67 00   mov  edi,67CEE8h
41C8DD  2B D6            sub  edx,esi
41C8DF  4F               dec  edi
41C8E0  8A 47 01         mov  al,[edi+1]
41C8E3  47               inc  edi
41C8E4  84 C0            test al,al
41C8E6  75 F8            jne  41C8E0
41C8E8  8B CA            mov  ecx,edx
41C8EA  C1 E9 02         shr  ecx,2
41C8ED  F3 A5            rep movsd
41C8EF  8B CA            mov  ecx,edx
41C8F1  83 E1 03         and  ecx,3
41C8F4  F3 A4            rep movsb
```

旧版 [robbery_item 的回跳记录](20261211-animal-purchase-hook-ingress.tsv#L2)对应 `41C8CF..41C8D3`。驻留层在原址写入五字节 `E9 rel32`，搬走的指令执行后回到 `41C8D4`。位于覆盖区外的 `41C8D6` 仍跳到原址加 2。

[windows_conversation_text.inc](../../modules/adapter/windows_conversation_text.inc#L165) 保留旧 ID `1885C` 的编号，移除其登记和分派。新 ID `188C0` 只覆盖 `41C8E8..41C8EC` 的两条寄存器指令。原 PE 直接跳转中未见指向这五个字节内部的分支。两次扫描均已结束，ESI 仍指向原物品名，EDX 已是包含终止符的字节数。适配模块从 ESI 取词，驻留层执行这两条指令后回到 `41C8ED`。原 `41C8C5` 的返回地址仍供 [windows_message_items.inc](../../modules/adapter/windows_message_items.inc#L240) 识别调用方。游戏继续复制、追加分隔符、构造对白和处理选项。

## 旧钩子与正式文件

[初始化](../../modules/adapter/module.cpp#L1903) 先调用 [retire_list_hooks](../../modules/adapter/abi1_hook_retirement.h#L169)。两处旧名单钩子沿用原有身份核对，先识别两处再恢复已安装的旧指令。原生字节未被替换时无需写入。沿用 [ABI 1 的 Slot 和回放块](../../src/loader/hook_host.cpp#L120)，未修改驻留库、序列化字段或游戏存档。

| 驻留版本 | install_hooks RVA | urwcn_inline_bridge RVA |
| --- | --- | --- |
| [历史版本 7342e826](20261211-animal-purchase-crash-analysis.txt#L79) | `62A6` | [`61A1`](20261211-animal-purchase-fix.md#L19) |
| 本机正式版本 `ebb9fde2` | `1D0D0` | `1C880` |

本机驻留库基址 `70D80000`，`70D94D54` 取安装函数 `70D9D0D0`，`70D9D34A` 取桥地址 `70D9C880`。修复前正式 Adapter 的 `6A916C4A` 登记 `1C8CF`，`6ACDEC90` 指明 ID `1885C`。新正式 DLL 的 `6A916E2A` 登记 `1C8E8`，`6ACDF0B0` 指明 ID `188C0`，`6AB4EA50` 保存原指令 `8B CA C1 E9 02`。`6A9E7D09..6A9E7D0C` 读取 `NativeFrame::esi`。旧站点常量留在退役函数内。

- 统一队列 `build.ps1 -Toolchain MinGW -Module adapter,catalog -Publish`，请求 `ec5fc2d747724d7db27e7672556f3813`，批次 `a1feec95e0dd4b85b02738a9a625a366`。已读取结果 JSON、批次日志和发布回执。增量构建成功，编译器有既有警告。
- 发布事务 `a7ac616e2554479ab55b87985dedb294` 更新 `package/modules/urwcn_adapter.dll`、`package/catalog/zh-CN/messages.tsv`、构建时间和清单。旧件均按原路径保存在 `回收/20261222-221611-a7ac616e2554479ab55b87985dedb294/package/`。同步了仓库已提交的词库，确保 `507F42` 等处的占位符与当前源码一致。未编辑译文，Catalog DLL 未变。
- 构建产物、正式 Adapter 和发布清单的 SHA-256 一致，均为 `f135aa6a8143bde93f0793f6c15c0ba00d72982b101fe680af91e6172f60533b`。发布时没有运行中的游戏进程，未请求热加载。没有启动游戏或执行测试。

## 既有待整改项

`modules/adapter/native_conversation_language.inc:6–13,121–139,152–185` 保存双方整段对话及其来源，并在重建时遍历调用显示函数。Mod 仍控制这部分页面内容和缓存重建，待按原生 UI 所有权要求整改。本次只调整了读取物品名的位置和退役旧钩子的方式，没有扩大这一机制。
