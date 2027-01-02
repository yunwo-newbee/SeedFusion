# 更新日志 / Changelog

## v1.2.1 (2027-01-02) — 代码型 mod 跨模块跳转修复（火焰纹章读档崩溃）、外部版本号同步

- **修复代码型 mod 在 kaiHEN 宿主路线下的读档崩溃（2168-0001）**：
  - 原因：SeedFusion 计算 kaiHEN 额外模块把 sdk 向后推的偏移时，把每个模块大小按 64K 对齐累加；kaiHEN/Loader 实际按 4K 页对齐连续排布。多出来的 `0x22000` 使 mod 中所有重编码的跨 sdk 跳转目标偏高，触发读档路径调用时落到 sdk 代码段之外（《Fire Emblem: Fortune's Weave》+ `FE-WLQS-0.8.1` 实测 PC=`sdk+0x89f990`，实际目标 `sdk+0x87d990`）。
  - 修复：改为按 4K 页对齐计算模块布局与额外模块占用；每次内置 mod 时动态读取 kaiHEN 布局（loose exefs 模块、attach 模块、`hen-log.txt` 记录的插件 core/plugins、`exceptions.txt`），按实际 NSO 镜像大小求和并重编码 mod 补丁中跨 sdk 的 B/BL/ADRP/ADR/LDR 指令。特斯拉/Tesla overlay（`.ovl`）不属于游戏模块，增减不影响；kaiHEN 游戏模块插件（如 NX2-Cheat）增减后重新内置一次 mod 即自动适配，不再写死布局。
  - 修复 mod 覆盖 SeedFusion 固定在 sdk 代码页尾部的钩子时的恢复逻辑（恢复原指令 / 版本号修复改为内联），保留版本修复不被 mod 覆盖。
- **版本号同步**：`APP_VERSION` 升至 1.2.1（`SEEDSWAP_VERSION` 仍为 1.14.0）；修复 `SeedFusion.nacp` 未随 Makefile 版本重建导致 HOME/hbmenu 外部显示仍是 1.1.2 的问题，界面、NACP、日志与更新检查统一为 1.2.1。
- **诊断日志增强**：启动时读取 erpt 错误报告并保存 `error-report-latest.bin`，同时抓取 kaiHEN creport 的 `crash-report.txt` 等附件到 `/config/seedswap/erpt-attach-*.bin`；standin 存档请求追踪写入 `/switch/seedswap/standin-trace.log`（上限 96KB/3000 行）；mod 内置日志列出每个额外模块的 sdk 偏移、模块布局与逐条跨模块重编码记录，便于后续排查。修复 standin 追踪打开存档目录时误关共享 `save_sd` 句柄导致进游戏即崩的问题。
- **发布包**：仅需覆盖 `SD:/switch/SeedFusion.nro`（`SeedFusion-v1.2.1.zip`，单文件）；kaiHEN 1.0.0 USB 插件与 v1.2.0 相同，无需重复替换。

## v1.2.0 (2026-12-31) — 移除全部金手指功能，金手指独立为 NX2-Cheat

- **移除金手指相关功能代码**：删除 SeedFusion 前端里的「金手指」页与金手指列表/开关/重命名/删除、`.sfce` 与 `cheats` 目录扫描、SFCE/CE 记录结构、内置 Cheat Engine/overlay 嵌入（`overlaymod.S`、`overlay/cheat-overlay.nso`）、金手指热键/设置项与相关中英文文案。保留一次性旧模块清理（`overlay_clear`/`overlay_clean_foreign_strays`），仅用于删除旧版本 SeedFusion 写入宿主目录的残留 subsdk，避免升级后游戏崩溃；不再注入任何模块。
- **金手指新项目**：NX2-Cheat — <https://github.com/yunwo-newbee/NX2-Cheat> （首个版本 v1.0.0：`/kaihen/plugins/sfcheat/sfcheat.nso` + `/switch/sfcheat/attach/core.nso` + `/switch/.overlays/sf-cheat.ovl`，Overlays 列表显示 `NX2-Cheat 1.0.0`）。
- **配套 kaiHEN 1.0.0 USB 插件**：Release 附件 `kaiHEN-1.0.0-nx2fork-USB-main-paths.zip`（nx2-flow fork USB 双 main 整合版，覆盖 `SD:/kaihen/bin/hen/main` 与 `SD:/kaihen/bin/ro/main`）。
- **保留此前两版优化**：
  - `Add Home (SD/机身)`：库中已有同版本游戏时，只执行安装进 HOME 这一步，不再重复转换。
  - `.nup` 直装 HOME 不再删除库副本（`nup_home.c` 直装快速通道默认需 `direct-nup-home` 标记，默认走保留库副本的流程），保留 Library 条目、图标与模组扫描，修复“安装后图标/入库丢失”的问题。
- **版本号**：APP_VERSION 1.2.0（SEEDSWAP_VERSION 1.14.0）。NRO 只依赖 `/switch/SeedFusion.nro`。

## 未发布（2026-12-29）— 游戏内 CE 触摸修复、旧金手指槽位通用重绑定

- **进程内触摸（最终方案）**：金手指 overlay 改为在游戏进程内直接读取 HID 共享内存的触摸区（`HidSharedMemory.touchscreen` @ +0x400，LIFO 第 tail 项），约 125Hz 锁存 tap/拖动滚动；不再依赖 `nn::hid::GetTouchScreenStates`（其坐标恒无效）与后台 kaiHEN 插件采样。全屏中文 CE 界面滑切、点按、关闭按钮恢复可用。
- **旧 SFCE 槽位通用重绑定（不再单游戏硬编码）**：
  - 模块身份匹配改为以“模块符号数”为准；保存的映射跨度（mapped span）只作旧文件兜底，并在成功绑定时刷新，不再因每次启动相邻区域不同而把 PRAGMATA 等旧 slot1 误判为 broken。
  - 新增通用锚点重搜：任何指针行解析失败时，按行内保存的偏移链扫描各模块数据区，找回能复现该行保存值的锚点（保存值已变化时，接受唯一结构匹配），写回该行的模块索引/偏移/模块身份，并自动存回原槽位文件，下次启动直接命中；扫描分帧（4MB/帧）执行不卡顿。
  - 无身份旧行的贪心猜测只在数值吻合时才记为长期身份，避免错误绑定固化。
- **诊断**：槽位自动加载/逐行 broken 状态写入 cheat 日志（含 mod/off/abs/n/val/id），便于后续排查。
- **subsdk 槽位占用判断（金手指/替身模块）**：
  - 选槽时把 `<宿主目录>/exefs/` 里已有的 loose `subsdkN`（其他模组、`.stub`、上次游戏残留）计入占用，不再只看 `exefs.nsp` 里的原生模块；金手指（overlay）与替身（stand-in）互相避开对方槽位。
  - 记录的槽位文件按模块自带特征识别（金手指：`libinject`/`SFCE`/`SeedFusion` 字符串；替身：`NX2STANDIN-` 标记，替身按游戏打完补丁后字节会变但标记不变），只有仍是我们模块时才算“自己的”；同名文件被别人占用时不会被删除或覆盖，会自动换到其他空闲槽并迁移。
  - 每次安装/清理都会扫描 `exefs/` 下所有 loose `subsdkN`，把未记录槽位里残留的旧金手指/旧替身副本（包括旧版本、旧槽位、宿主目录被收回重加后的残留）删掉，避免多份模块同时加载或覆盖游戏原生 `subsdkN` 导致游戏打不开。
  - Switch 2 宿主（04 开头 TID）只剩最后一个空闲槽时留给 kaiHEN 的 attach 模块（`/kaihen/bin/attach/subsdk`）；槽位选择结果写入日志（native/loose/stand/slot）。

## v1.1.5 (2026-12-28) — 金手指稳定写保护、去重与列表归属修复；代码型模组崩溃修复

- **金手指列表归属修复**：`ce-slotN.sfce` 继续只使用 `ce-slot1..4.sfce` 经典文件名（不再附加 TID 后缀，保证游戏内 CE 兼容读取）；金手指列表按文件所在内容游戏自己的目录显示名称/图标，修复同一内容游戏或宿主出现两个“艾略特 slot1”的问题，时之笛宿主自己的槽位不会再误显示成当前内容游戏。
- **PRAGMATA 指针链与写入稳定保护**：
  - `delete broken` 现在除了删除断链，还会把指向同一最终地址的多条有效链去重（只保留第一条），避免 `watch all` 后列表堆满同地址项。
  - 新增写入稳定保护：同一解析地址与数值需连续约 2 秒（4 次刷新）保持稳定，才允许 `set` / `lock`，避免首次进游戏指针尚未稳定（如读到 57 而非 6777）时修改导致游戏报错退出。
  - 进一步移除 CE 每帧重解析与调试用 SD 写入，降低游戏内卡顿。
- **CE 文档补充**：`docs/CHEAT_GUIDE.md` 完善 `watch all` + `delete broken` 找真实指针链的标准筛选流程（保存候选链 → 重启筛选断链/去重 → 锁定真实链 → 再保存）。
- **界面修复**：修复弹窗文本 `\n` 转义导致的换行异常；“添加到主页”确认框底部提示改为单独一行（`X SD 卡`、`A 机身内存`、`Y 隐藏提示`），不再被挤压裁切。
- **代码型 mod 启动崩溃修复**：应用 IPS/code mod 前检测补丁是否覆盖 SeedFusion 放在代码页尾部的修复钩子（启动 Logo 自动关闭、版本号修复），若覆盖则先还原被挂钩函数的原始指令再写入 mod；修复《Fire Emblem: Fortune's Weave》在时之笛宿主下开启 `FE-WLQS-0.8.1` 等代码型 mod 启动即“由于发生错误，软件已关闭”的问题（启动 Logo 改由后备逻辑关闭，可能多停留约 6 秒）。
- **移除 slot9 日志写入**：standin（subsdk9）不再创建或写入 `/nx2-flow/romfs-log.txt`，准备模式（prepared）运行游戏时不再往 SD 卡写日志。
- **发布包**：本次仅需替换 `switch/SeedFusion.nro`（新版本内置新版 overlay）；`libinject-plugin.nso` 与 kaiHEN 要求（20261219.1）无变化，沿用 v1.1.2 安装包即可。

## v1.1.2 (2026-12-27) — Native .txt 金手指（Atmosphère/Lichii）、中文显示与金手指/overlay 卡顿修复

- **新增 Native `.txt` 金手指解析**：支持 Atmosphère / Lichii 风格 `.txt`（Load/Store、寄存器运算、条件、按键条件等），文件放在 `SD:/switch/seedswap/cheats/<内容TID>/<BID>.txt`（与 SFCE 同目录，大小写不敏感）；只读 `seedswap/cheats`，不扫描 `/atmosphere/contents`、`/nx2-flow`。启动时所有条目强制关闭，进游戏后手动开启才写入。
- **游戏内中文显示**：overlay 改用 18×18 2-bit 点阵中文字库（放 `.data`，避免撑爆可执行镜像），中文条目名称/提示可正常显示，同时保持塞尔达（Switch 2 NUP）正常启动不崩。
- **Switch 2 主模块基址定位修复**：主模块代码区为 execute-only（`p4`，`prevent_code_reads`）映射，改用“代码补丁偏移是否落在可执行内存区间”判定基址，不再因为读代码失败误选堆区假基址；卢比/弹药/魔法等指针类金手指在《塞尔达传说：时之笛》实测生效。
- **彻底修复游戏内卡顿**：
  - 关闭 overlay/插件写 SD 卡日志（不再生成 `libinject-diag.log` / 周期性诊断日志，日志仅留在内存 Console）；
  - `state.ini` 内容 TID/BID 每个游戏只解析一次并缓存，不再每 120 帧跨进程读 SD；
  - 停止每 6 帧轮询 kaihen-overlay IPC 与失败重连；
  - 基址确定后停止周期性模块/符号表重扫；移除按键诊断 SD 写入；CE 监视项解析降频。
- **CE/SFCE 体验修复**：未命名条目默认 `unnamed` 可直接 `add`（配合 `watch all` 保存候选链）；长行 `del` 按钮换行不再被裁切；内容游戏目录隔离；默认关闭不自动套用；`watch all` + `delete broken` 标准筛选流程文档化（见 `docs/CHEAT_GUIDE.md` 与 Release 说明）。
- **发布附件仍为 3 个**：`SeedFusion-v1.1.2.zip`（`switch/SeedFusion.nro` + `kaihen/plugins/libinject-plugin/libinject-plugin.nso`，带 SD 路径）、`kaiHEN-20261219.1-nx2fork-main.zip`（USB 插件双 main）、`SeedFusion-PC-Converter-v1.6.zip`（PC 转换器独立版，不含 `prod.keys`）。

## v1.1.1 (2026-12-26) — 金手指 SFCE 稳定化、每行标签/重命名、删除金手指与指针扫描增强

- **Pointer scan（指针扫描）增强**：以运行时模块真实结束地址作为扫描边界，支持识别超过 64MB 的锚点偏移（例如 `mod1+0x7b97458` 这类大偏移不再漏掉）；每一级深度都会完整扫描所有可读非执行区域，模块区间不再混入候选 RW 区域；候选节点增加哈希去重、堆排序和 4 字节对齐过滤；每个锚点最多保留 2 条链，总链上限提高到 16；结果列表显示断链状态（`P <chain broken> = ??`），重开游戏后可清楚看到哪些链失效。
- **下拉框/输入去抖**：修复在 Value scan 里选择 `type`、`compare` 时偶尔选不中或跳回上一项的问题（2 帧输入去抖）。
- **SFCE 保存/加载修复**：
  - 修复删掉多余 watched 后重启又复活的问题；`add` 现在只保存当前 Watch 列表里、且标签等于当前项目名的行，不再自动追加未 watch 的指针扫描候选链。
  - SFCE 的 `W|...` 行新增第 17 字段 `lock`（`1` 启动后自动锁定写入，`0` 只监视不写）；旧文件缺省按未锁定加载，避免旧锁定值偷偷覆盖新改的值。
  - 修复重复行互相覆盖：同一指针链重复点 watch 只更新原行，加载时同标签同目标合并为一条；`kMaxWatches` 上限提高到 32。
  - 加载时解析 `[分组名]` 并写到该组每一行标签；无分组头的旧平铺 `W|` 行仍兼容（显示 `[unnamed]`）。
- **Watch/Lock 体验**：
  - 新增 `delete broken`（一键删除解析失败的断链）和 Pointer scan 的 `watch all`（全部链加入 Watch/Lock，默认不锁定，保留已有锁定状态，方便保存后重启筛选真实地址再删除断链）。
  - Watch/Lock 顶部改为 `rename: [名称] [edit]`；每行地址前显示可点击的 `[标签]`。在 rename 框输入新名字后，点某行的 `[标签]` 会立即把该行改名为新名称；点 `add` 时若旧标签已从所有行上替换掉，会把文件里的 `[旧名]` 分组原地更新为 `[新名]`（继承原开关状态）；只改一部分行则只按当前名称追加/更新，不覆盖其它项目分组（如金币、魔法）。
  - rename 框为空时，点某行 `[标签]` 会把它复制到输入框；新加入的 watch 自动继承 rename 框里的名称。
- **SeedFusion「模组 → 金手指」**：
  - 金手指内容对话框新增 **删除金手指**：按 `-` 弹出确认，按 `A` 删除当前选中的分组及其全部 `W` 记录，其它分组保留；如果删的是该 `.sfce` 最后一条，会移除空的 `.sfce` 文件。原有的 `X` 重命名（中文名称）继续可用。
  - 每条副标题继续标注地址类型（`绝对地址·仅本次有效` / `指针链·可跨启动` / `含指针链`）。
- **未命名默认 `unnamed`**：rename 框留空时，`watch` / `watch all` 新加入的行自动打上 `[unnamed]` 标签，`add` 可直接保存/更新 `[unnamed]` 分组（不再要求先输入名称），方便 `watch all` 后立即保存候选指针链；有名称时行为不变。
- **Watch 行长按钮换行**：`P 0x... = ...` 这类长行会把 `use` / `set` / `del` 自动换到下一行，避免 `del` 被右边界裁切看不见。
- **SFCE 保存目录改为内容游戏 Title ID**：游戏内 Cheat Engine 不再用宿主（Switch 2 Edition 外壳）Title ID 保存/加载金手指，而是从 `SD:/switch/seedswap/state.ini` 的 `active.<宿主ID>=<内容ID>` 解析当前内容游戏，把 `ce-slot1..4.sfce` 写到 `SD:/switch/seedswap/cheats/<内容ID>/`（例如艾略特 `0400b6302227e000`），并与 SeedFusion「金手指」列表读取目录保持一致；宿主换内容游戏时不会再串读同一份金手指。旧宿主目录下的 `.sfce` 不再自动加载。配套更新 `libinject-plugin.nso`（新增 `CeGetContentId` 指令读取 `state.ini`），安装后需重启一次 Switch。
- **发布包调整**：本次只发布 3 个附件——`SeedFusion-v1.1.1.zip`（`SeedFusion.nro` + `libinject-plugin.nso` 组合包，含 SD 路径）、`kaiHEN-20261219.1-nx2fork-main.zip`（USB 挂载/U 盘直跑双 main 升级包）、`SeedFusion-PC-Converter-v1.6.zip`（PC 转换器独立版，不含 `prod.keys`）。
- **SFCE 命名规范与金手指教程**：完整规范见仓库 `docs/SFCE_FORMAT.md`；本次 Release 说明包含命名规则与详细图文步骤版教程。

## v1.1.0 (2026-12-23) — 指针扫描修复（1–5 级深度 / 偏移范围可调）+ PC 转换器 v1.6

- Cheat Engine v0.8：Pointer scan 新增 `max depth` 滑块，可按 1–5 级自行选择指针链深度（默认 3 级，沿用旧行为）；指针链最多保存 5 级偏移。
- 单轮指针扫描的候选节点上限从 192 提高到 512，深度 4–5 级时不会过早把候选截断。
- SFCE 存档格式向后兼容扩展：`W|...` 行支持 `off0..off4` 共 5 级偏移（新格式 16 字段）；旧版 14 字段（3 级）存档仍可正常读取，新存档在 SeedFusion「模组 → 金手指」列表中同样可识别与开关。
- 修复 Pointer scan 的 `max depth` 设置会在开始扫描时被重置的问题：界面选择的深度单独保存，扫描开始后不会被覆盖，默认 3 级（1–5 级可选）。
- 修复 Pointer scan 在 Switch 2 地址空间映射较多时会撞到 8192 个内存区域上限、只扫一层就报 `no stable pointer chain found` 的问题；区域上限提高到 1048576，并在日志里输出扫描到的区域数/字节数以便确认。
- Pointer scan 默认 `max offset` 从 0x800 提高到 0x4000（滑块上限 65536），避免金币等字段距指针基址超过 2KB 时一个候选都搜不到；日志补充 `ptr self` / `ptr tgt` / `ptr best` 诊断。
- MTP「分包转」在电脑端传输未完成就断开时，会直接提示已传/总大小（例如资源管理器重启导致传输中断），不再启动转换并误报 `.nup` 文件损坏。
- **PC 转换器 v1.6（独立版）**：新增 NS1 包（`.nsp / .nsz / .xci / .xcz`）转换支持，由随包附带的 `SeedFusion-NSP-Tool.exe` 复用主机端 C 转换后端（源码见 `tools/pc-nsp-helper/`），输出与主机端一致的 SeedFusion 游戏目录。

## v1.0.21 (2026-12-23) — 游戏内 Cheat Engine 界面布局修复（不超出右边界）

- Value scan：`type` 与 `compare` 两个下拉各占一行，不再把右侧的 `= value` 选框顶出面板；下拉标签改短为 `compare`。
- 选中结果后的按钮拆成两行：第一行 `write value to selected`，第二行 `freeze selected` / `watch selected` / `find pointers`，不再被右边界裁掉文字。
- Watch / Lock 行去掉值后面的类型后缀（类型仍写在 SFCE 条目的名字里），避免 `use/set/del` 被挤出；指针链结果的地址并入链描述行，`use` / `watch+lock` 单独一行。
- Save / reuse（SFCE）底部英文说明行缩短到面板宽度内；`Files:` 路径省略为 `<tid>`。
- 仅需替换 `SeedFusion.nro`（内嵌新版 overlay，Cheat Engine v0.7）。

## v1.0.20 (2026-12-23) — 金手指类型与比较方式补全（对齐 EdiZon SE）

- 参照 Switch 1 大气层的 EdiZon SE，数据类型补全为 10 种：u8 / u16 / u32 / u64、s8 / s16 / s32 / s64、float f32、double f64（本次新增 s8、s16、s64）。
- 比较方式补全为 10 种，首次扫描（First scan）与再次扫描（Next scan）都可用：`= value`、`!= value`、`> value`、`< value`、`>= value`、`<= value`、`changed`、`increased`、`decreased`、`unchanged`；浮点与有符号类型按真实数值大小比较。首次扫描选后 4 种动态比较时按 `= value` 处理。
- 数值输入：有符号类型与浮点都有 `-` 键，浮点有 `.` 键；`+1 / -1` 对有符号类型允许从 0 减到负数。
- SFCE 类型列新增 7=s8、8=s16、9=s64（0..6 含义不变），旧存档照常加载。
- 需替换压缩包内 `SeedFusion.nro`（内嵌新版 overlay，Cheat Engine v0.6）。

## v1.0.19 (2026-12-23) — 金手指新增浮点/64 位等数据类型

- 游戏内 Cheat Engine 的 `type` 新增 **float f32 (4 bytes)**、**double f64 (8 bytes)**、**u64 (8 bytes)**、**s32 (4 bytes)**，连同原有 u32/u16/u8 共 7 种；扫描、再次扫描（=值/变化/增减/未变，浮点与有符号按数值比较）、写入、watch/lock 冻结、指针链锁定全部支持。
- 数值输入从纯整数键改为文本框式：浮点类型多出 `.` 按钮，浮点与 s32 多出 `-` 按钮，`+1/-1` 对浮点按 ±1.0 步进；结果列表与 watch 列表按类型显示（浮点最多 3 位小数并去掉末尾 0）。
- SFCE 文件兼容旧格式：`W|` 行的 `type` 列沿用 0=u32 1=u16 2=u8，新增 3=f32 4=f64 5=u64 6=s32；`value` 列存数值的原始位（浮点为其 IEEE-754 位模式），旧存档可照常加载。
- 需同时替换压缩包内的 `SeedFusion.nro`（内嵌新版 overlay，Cheat Engine v0.5）。

## v1.0.18 (2026-12-23) — 金手指列表显示内容游戏图标 + 地址类型提示

- 修复「模组 → 金手指」列表里 `.sfce` 条目显示宿主（Switch 2 Edition）游戏图标/名称的问题：改为显示该宿主当前正在运行的内容游戏（`state.ini` 的 `active.<宿主>`）的图标、名称与标题 ID；如果宿主里跑的就是它本身则保持原样。
- SeedFusion「金手指内容」对话框每条副标题标注地址类型：`绝对地址·仅本次有效`（`ptr=0`，每次进游戏地址都会变，重启后需重新搜索）或 `指针链·可跨启动`（`ptr=1`）。
- 金手指详情页提示同步补充说明：绝对地址仅当次有效；需跨启动复用请在游戏内 CE 里对地址 `find pointers` → `watch+lock` 存成指针链。
- 仅需替换 `SeedFusion.nro`（插件与 kaiHEN 要求不变，压缩包内仍是 v1.0.17 的 `libinject-plugin.nso`）。

## v1.0.17 (2026-12-23) — 金手指命名分组与追加保存（SFCE）

- 游戏内 Cheat Engine 的 SFCE 面板改为「命名 + 追加」：name 旁的 edit 打开屏幕键盘输入名称（A–Z、0–9、空格、-、_）；槽位按钮改为 add（把当前 Watch/Lock 列表作为新分组 [名称] 追加到 ce-slotN.sfce，不再覆盖已有条目）/ load / wipe。
- .sfce 新增命名分组格式：[金币9999] 头行后跟随该组的若干 W|... 行；旧的无分组 .sfce 仍兼容（每条 W 行独立）。
- SeedFusion「金手指内容」对话框：按分组显示自定义名称，副标题显示「实时内存条目 · N 条」；A 切换整组开关（同时改写该组所有 W 行的 on 字段），X 用系统键盘重命名（支持中文），Y 全开/全关。
- 修复内置 libinject-plugin.nso 写 SD 失败（save failed (SD write error, wrote -1/...)）：写入改为多写法回退并记录诊断日志，.sfce 现已可正常保存、可被游戏启动时自动加载。
- 需更新压缩包内的 SeedFusion.nro 与 libinject-plugin.nso（仍要求 kaiHEN 20261219.1）。

## v1.0.16 (2026-12-23) — 金手指配置保存/复用（SFCE）

- 游戏内 Cheat Engine 新增 **Save / reuse (SFCE config)**：4 个槽位，可把当前 Watch/Lock 列表、冻结值、u32/u16/u8 类型、指针链保存为 `SD:/switch/seedswap/cheats/<标题ID>/ce-slot1..4.sfce`。
- 新增 `libinject-plugin.nso` 分块 SD 读写 IPC（`SdReadChunk` / `SdWriteChunk`），游戏中无需退出即可保存/载入配置；启动游戏时自动读取当前标题目录下 4 个槽位里已开启的条目并应用。
- SeedFusion「模组 → 金手指」现在识别 `.sfce` 文件：与 `.pchtxt` 一样列出、打开后多选条目；按 A 勾选/取消会直接改写 `.sfce` 的 `on` 字段，无需按 X 写入游戏文件（启动游戏后由 Cheat Engine 自动加载并锁定）。
- 需更新压缩包内的 `libinject-plugin.nso` 与 `SeedFusion.nro`（仍要求 kaiHEN 20261219.1）。


## v1.0.15 (2026-12-23) — 金手指动态功能：冻结锁定、动态比较扫描、指针扫描

- 游戏内 Cheat Engine 新增 **Watch / Lock** 列表：扫描结果可 `watch selected` 或 `freeze selected`，勾选 `lock` 后每帧自动写回目标值（即使关闭 Hub 也持续生效），支持 `set` 用当前键盘数值改写、`use` 跳转到地址、`del` 删除、一键解冻 / 清空；最多 16 条。
- 新增第二次扫描比较模式：`= value`、`changed`、`increased`、`decreased`、`unchanged`，首次扫描会记录基线值，再次扫描按变化筛选，适合不知道精确数值或持续变化的血量/金币。
- 新增 **Pointer scan**：对选中结果搜索稳定指针链（最多 3 级、可调偏移范围 0x20–0x2000），自动锚定到模块基址并显示 `#模块+偏移 -> +偏移 -> target`；可 `use` 跳到解析地址，或 `watch+lock` 生成多级指针锁定，每帧自动解引用并写回数值。
- 重建内置 `overlay/cheat-overlay.nso`（libinject Hub + Cheat Engine v0.3）；SeedFusion 模组→金手指页说明同步更新。
- 仍需 kaiHEN 20261219.1 与新版 `libinject-plugin.nso`（压缩包内已包含）。

## v1.0.14 (2026-12-23) — 对齐 SeedSwap 1.13.0

- 后端整体对齐上游 SeedSwap 1.13.0：Switch 2 Edition DLC、`.nup` 直装主页、HOME 预写数据、签名插件更新、修复补丁与版本检测等；版本号仍为 SeedFusion `1.0.14`（SeedSwap 核心 `1.13.0`）。
- **Switch 2 Edition DLC**：转换页对 DLC 会显示所有适用副本（库中 / 主页、Switch 1 版 / Switch 2 版），多副本时弹出选择；添加到 Switch 2 版主页游戏时文件放到 SD 卡 kaiHEN 目录（beside），不再误报不适用。
- **`.nup` 直接安装到主页**：符合条件的 `.nup` 可以直接写入主页（SD / 机身内存），无需先转进库，节省一份空间；主页添加对话框会分别显示两种位置的可用空间和方式。
- **主页管理**：宿主列表按 `X` 可移除宿主（游戏本体、存档与库中内容保留）；启动时会自动清理已不在主机上的失效宿主并提示。
- **在线更新检查**：标题栏新增「检查更新」按钮（主页也可按 `-`），检查到新版本可查看更新说明并直接下载替换 SD 卡上的 `SeedFusion.nro`，旧版保留为 `.bak`。
- 保留本 fork 的中文界面、触摸交互、MTP / U 盘文件管理器、模组 / 金手指页面与既有修复。

## v1.0.13 (2026-12-23) — 修复金手指热键不生效与模块误装

- 修复「模组 → 金手指」切换组合键后实际仍只能用 `L + ↓` 的问题：更新 `libinject-plugin.nso`，补齐 `cfgGetInt` / `cfgSetInt`，启动时正确读取 `/kaihen/config/overlay.ini` 的 `key_combo`（`L+↓ / ZL+↓ / ZL+ZR / L+R+↓ / L+R` 均生效）。**需要把压缩包里的 `kaihen/plugins/libinject-plugin/libinject-plugin.nso` 覆盖到 SD 卡并重启一次 Switch。**
- 32 位游戏不再安装 64 位金手指 overlay；若旧标记残留会清理并在 `log.txt` 记录 `removed (32-bit game cannot load the 64-bit module)`。
- 重新编译修正版本号（界面/启动日志显示 `1.0.13`），解决改版本号后仍打印 `1.0.11` 的增量编译问题。

## v1.0.12 (2026-12-22) — 内置游戏内实时金手指（通用）与热键设置

- 将 libinject Hub + Cheat Engine 直接集成进 SeedFusion：`host_dress` 会在当前宿主目录的 `exefs/` 自动写入单文件 `subsdkN`（固定在次高空闲槽位，最高槽位留给内置 stand-in），通过宿主运行的任意 64 位游戏（SD 库与 U 盘直跑）都会自带游戏内 Hub，无需再手动放 `subsdk7`/`subsdk8`。
- 游戏内按 `L + ↓` 打开 Hub → **Cheat Engine**：数字键盘输入数值（u32/u16/u8），`First scan` 分帧扫描可写内存，回游戏改变数值后 `Next scan` 筛选，`use` 选中并 `write value to selected` 改写；原内存查看/字节编辑保留。
- 「模组 → 金手指」页最上方新增 **游戏内实时金手指** 设置行：按 A 开关（关闭会移除宿主里的内置模块，开启会重新安装），按 X 在预设组合键间切换：`L + ↓`、`ZL + ↓`、`ZL + ZR`、`L + R + ↓`、`L + R`；也可点右侧组合键框切换。设置会同步写入 `config.ini` 和 `/kaihen/config/overlay.ini` 的 `key_combo`，与 Hub 内热键设置共用。
- 旧的独立 `pchtxt/.ips/.ips32` 静态金手指管理保留不变；X 在设置行切热键，在其他行仍是写入/内置。32 位游戏会跳过内置实时模块。

## v1.0.11 (2026-12-22) — 修复 MTP 转换覆盖宿主游戏与覆盖已有存档

- 修复通过 MTP 后台转换时使用启动时的旧游戏库状态的问题：转换前重新读取当前库与 `state.ini`，避免界面中已切换/删除游戏后，后台仍把旧游戏当成当前激活内容。
- 转换更新时只有宿主文件夹里的 `exefs.nsp` 确实属于该游戏，才原位写入宿主目录；否则写回 `switch/seedswap/games/<游戏ID>`，不再覆盖宿主文件夹里的其他游戏。
- 首次迁移宿主存档到 SD 存档槽时，如果该游戏槽已有存档文件则保留原存档，不再用宿主存档覆盖后删除。

## v1.0.10 (2026-12-22) — 启动提速：跳过重复写入与重复扫描

- `standin` 注入：宿主 `exefs/subsdkN` 内容与标记已一致时直接跳过删除/重写和 flush，仅首次或内容变化时写入；`.stand-in` 标记与宿主 `sdsave.seedswap` 标记内容相同也不再重写，恢复接近 v1.0.6 的启动速度。
- 旧 nx2.ini 的 `usb_urb/usb_urbs` 修复扫描只执行一次，完成后在 `config/seedswap` 写入完成标记，后续启动不再遍历所有宿主目录。
- `needs_temp` 判定结果只扫描一次并回填：SD 库游戏写回 `game.ini`，仅存于 U 盘的游戏从 U 盘 `game.ini` 读取并在宿主目录缓存结果；运行后插入 U 盘切换时也能直接读到，不会每次启动重新扫描 `exefs.nsp`。转换/安装阶段生成的 `game.ini` 已包含 `needs_temp`。
- U 盘页原有热插拔重扫保留：未挂载时进入 U 盘页会自动重扫，也可按 Y 强制重新扫描。

## v1.0.9 (2026-12-22) — 借壳模式缓存存储改为 SD 卡提供，消除「空间已满 4.0MB」提示

- 64 位借壳游戏启用 SD 存档时，内置 stand-in 会在请求发给系统前直接应答 `CreateCacheStorage`（applet 命令 27）和 `GetCacheStorageSize`（fsp-srv 命令 34），不再让系统弹出「空间已满，需要 4.0MB 剩余空间」对话框。
- `OpenSaveDataFileSystem`（51/53）支持缓存存储类型（kind 5）：缓存目录放在 `<saves>/cache/<index>`，例如 `switch/seedswap/saves/01007e301aa90000/cache/0000`；32 位游戏与未启用 SD 存档的模式不受影响。
- 宿主 SDK 修复同时将 `nn::fs::CreateCacheStorage` 在借壳模式下直接返回成功，避免游戏再次向系统申请缓存空间；`MountCacheStorage` 仍使用原有 RAM disk 或 SD 缓存目录方案。

## v1.0.8 (2026-12-22) — 64 位借壳游戏改用 SD 卡直接存档（不再交换/扩容宿主存档）

- 64 位非 Switch 2 自制游戏（如《雷顿教授与蒸汽新世界》）在借壳模式下改由内置 stand-in 的 `NX2STANDIN-SAV1` 直接把账号/设备存档读写到 SD 卡 `switch/seedswap/saves/<title id>/<user id>`，不再占用宿主游戏的存档配额，也不再调用 `fsExtendSaveDataFileSystem` 扩容宿主存档，因此不会出现「空间已满，需要 4.0MB 剩余空间」或扩容后无法缩小的问题。
- 升级后首次打开当前激活的 64 位游戏时，会把宿主真实存档中的旧进度一次性迁移到对应 SD 存档槽；之后切换游戏不再用宿主旧存档覆盖 SD 槽，也不再要求宿主存档存在或足够大。
- 存档备份/恢复、退出切换、U 盘运行均适配 SD 存档槽位；32 位游戏、Switch 2 原版/自制游戏及内置宿主仍沿用原有宿主存档交换逻辑。
- stand-in 的 `<user id>` 目录命名顺序修正为与 SeedFusion 存档槽一致（按用户 ID 字节顺序）。内置 `standin.nso` 与 `standin-lang.nso` 已重新编译。

## v1.0.7 (2026-12-22) — 借壳模式通用临时存储支持（修复 2002-6070）

- 修复《雷顿教授与蒸汽新世界》等 NS1 游戏在借壳模式启动即报 `2002-6070`（`0x2f6c02`）的问题：不再按 title ID 逐个打补丁，而是由内置 stand-in 模块拦截 `fsp-srv` 的临时存储打开请求（`OpenSaveDataFileSystem` 51/53，space 3 / type 4），重定向到 SD 卡 `saves/<title id>/temp`。
- 同时拦截 `appletOE` 的 `IApplicationFunctions` 命令 27（`CreateCacheStorage`）：宿主 `control.nacp` 常常没有分配缓存存储，真实系统会返回 `0x2f6c02` 导致游戏 SDK 在 `EOS_Initialize` 阶段退出；stand-in 在该命令返回 `0x2f6c02` 时改写为成功（游戏实际使用的 `MountCacheStorage` 已由 RAM disk 补丁接管）。
- 转换时识别游戏是否为临时存储需求并写入 `game.ini` 的 `needs_temp`；库中旧转换的游戏没有该字段时，启动时读取游戏自身的 `exefs.nsp` 自动判定。
- 借壳注入 stand-in 时写入临时存储目录标记，每次启动/切换前清空该游戏的 `temp` 目录；已选定的游戏语言仍可与临时存储同时生效。
- 32 位游戏与 HOME 安装保持原有行为；Home 模式本身已有独立的临时存储空间。

## v1.0.6 (2026-12-22) — 修复 .nup 自带 DLC 漏装（Switch 端 + PC 转换器 v1.5）

- 修复 SeedMTP 流式转换 `.nup`（“分包转”/Add Home）时，内置 DLC 因早期分块已被删除而重新识别 `.nup` 失败、被当作非 NSP 跳过的问题。Super Mario Party Jamboree 这类自带 DLC 的 `.nup` 现在会完整转出约 13.2G（本体 5.79G + DLC 7.38G），不再只剩 5.79G。
- 计划阶段把 `.nup` 内置 add-on 的 romfs 大小计入转换所需空间；检测到内置 DLC 时保留流式分块，待 base 转换和 DLC 追加完成后再释放分块，避免占用双份空间。
- 修复 Add Home 流程在转换完成后仍持有全部分块就复制 HOME NCA 的情况：传输结束后先释放分块，再安装到主页。
- 把 `NewPack.name` 从 96 字节扩到 160 字节，避免长文件名在日志里被截断成 `... [FIXED].` 误导排查。
- **PC 转换器 v1.5**：同步支持 `.nup` 自带 DLC——基础转换后调用新增的 `SeedFusion-DLC-Tool.exe`（与主机端 `dlc_game.c`/`aoc.c` 同源代码），把 DLC 追加进 `romfs.bin` 的 `__aoc/` 并修补 `exefs.nsp`，输出与 Switch 端一致的完整游戏目录；已用 Jamboree 实测输出 13,168,938,780 字节的 `romfs.bin`（与主机端结果一致）。
- 同版 Release 提供三个文件：`SeedFusion-v1.0.6.zip`（Switch NRO）、`SeedFusion-PC-Converter-v1.5.zip`（Windows PC 转换器）、`kaiHEN-20261219.1-nx2fork-main.zip`（需覆盖官方 20261219.1 的 `hen/main` 与 `ro/main`）。

## v1.0.5 (2026-12-22) — 在 v1.0.4 基础上新增 Over USB「Add Home」安装

- 在 v1.0.4 对齐版基础上新增 MTP 投递盘：`Add Home (SD)` 与 `Add Home (Internal)`，对应本机收件箱 `SD:/switch/seedswap/inbox/addhome-sd|addhome-nand`。
- `.nup` 经 USB 拷贝时直接流式读入，不占用 SD 卡整包空间；程序先打包 HOME 占位包并转换进库，再由 `home_install` 把游戏文件写入主页（SD 或机身），完成后默认删除库中临时副本（`SD:/config/seedswap/keep-nup-library` 可保留）。
- `.nsp/.nsz/.xci/.xcz` 先落到 SD 收件箱，拷贝完成后从原包直装到主页（需要 `prod.keys`），成功后删除收件箱副本。
- 已实机验证通过，合入正式版发布。
- 同版 Release 另附 `kaiHEN-20261219.1-nx2fork-main.zip`：基于官方 kaiHEN 20261219.1 + nx2-flow fork 的 `hen/main`、`ro/main`，在官方 20261219.1 结构上覆盖这两个原版文件使用。

## v1.0.4 (2026-12-22) — 转换后端对齐 SeedSwap 1.12.0（不含 Over USB 安装）

- **转换后端同步 SeedSwap v1.12.0**：应用版本显示 `1.0.4`，`VERSION` 来源标记更新为 `1.12.0`；本次只对齐核心转换/库管理功能，上游新增的 Over USB「Add Home」安装功能暂不并入正式版，放到独立分支验证。
- **新模块名与语言补丁**：兼容新版本游戏将 `sdk` 模块改名为 `nnSdk`（`stage_is_sdk()`），语言修正在 main 超过 2 GiB 时也会纳入 `main_look`，并适配新的语言注入逻辑与规范语言码返回。
- **NUP 结构支持扩展**：支持 update 内层 `program/1/exefs|romfs`、仅代码更新（code-only update）、空 base 结构，放宽为只要求 `main` 等必需项；DLC 大流式包补齐 RomFS 表校验。
- **NCZ DLC 读取**：新增 `.ncz` 压缩 DLC 的读取与校验，支持解包/校验压缩数据段。
- **NCA 签名验证兼容**：新增另一种 NCA header 签名布局验证；Host / HOME 的 donor 选择增加 ACID 覆盖检查，避免选中无法为游戏签名的宿主。
- **主页与宿主改进**：主页列表/详情会标记「安装未完成」；主页操作菜单把「修复主页条目」移到第一项、「从主页移除」移到最后一项；宿主列表显示 Switch 2 Edition / 需要从它启动一次 SeedSwap 等状态（`EDITION_HOSTS` 默认仍为 0）。
- **防息屏计数**：`plat_keep_awake()` 增加引用计数并保留 SeedFusion 的全程防息屏逻辑，避免嵌套调用提前关闭防息屏。
- 新增/变更的界面文案已同步补入中英文 i18n 表。

## v1.0.3 (2026-12-19) — 取消「区域语言解锁」+ 跟进 nx2-flow 0.9.0 的 stand-in

- **内嵌 stand-in 模块升级到 nx2-flow 0.9.0 同源版本**：改用 Olmectron/kaihen `nx2-usb-romfs-autoloader-20261208.1` 分支的 standin 源码（数据段含 `SAC1` 服务列表、`SAV1` 存档落卡、`AOC1` DLC 读卡、`ROM1` prepared 映射四个槽位），编译产物与 nx2-flow 0.9.0 发布包里的 `standin.nso` 一致（56,229 字节）；SeedFusion 自己的 `NX2STANDIN-LNG1`「游戏语言」补丁已在源码中重新并入（`standin-lang.nso` 57,317 字节），构建不再依赖 docker，`standin/include` 内置了 fork 的 kaihen 头文件。
- **32 位游戏不再被写入 64 位 stand-in**：stand-in 模块是 AArch64 NSO，32 位游戏进程无法加载；此前在库里给 32 位游戏选了语言仍会被写进 `exefs/subsdkN`。现在按 `main.npdm` 的 META 标志（bit0=64 位）判断，32 位游戏一律跳过（语言也不会被篡改）；32 位游戏经 LayeredFS 以宿主 `main.npdm` 启动、存档由 SeedFusion 原有的备份/还原机制处理。

- **移除库页 `ZL` 语言弹窗里的「解除区域语言（写入补丁）」一行**：该功能是按游戏逐个逆向代码打补丁，内置规则只有《零 红蝶》一条，无法通用，选其它游戏只会提示“没有内置的区域补丁”；弹窗恢复为 16 项语言（4×4 网格）。
- **PC 转换器 v1.4（独立版）**：取消 NX2-FLOW 相关功能——不再提供「解压 exefs.nsp 以适配 nx2-flow」选项，只输出标准游戏目录（`exefs.nsp` + `romfs.bin` + `game.ini` + 可选 `control.nacp`/`icon.jpg`），不生成 `exefs/` 等多余文件夹（上一版 v1.3 生成的多余文件夹会让 SeedFusion 按 R3 回传时校验报错并导致游戏文件丢失）；转换器自带 Python 3.15.2 运行时（内置在软件根目录 `python/` 下，含 tkinter、compression.zstd、Pillow），解压后双击 `启动转换器.bat` 即可运行，电脑上无需安装 Python。
- 1.0.0–1.0.2 已写入过区域补丁的游戏不受影响：旧备份的检测与“任天堂兼容补丁 / 区域补丁互斥”保护仍在。要还原原版，把游戏目录下的 `exefs.nsp.bak`、`game.ini.bak` 改回 `exefs.nsp`、`game.ini` 并删掉多余的 `exefs.nsp` 即可（或继续用 1.0.2 关闭）。

## v1.0.2 (2026-12-18) — 转换后端对齐 SeedSwap 1.11.0

- 修正界面左上角版本号：应用版本与 SeedSwap 转换后端版本拆开，界面与 NACP 显示 `APP_VERSION`（v1.0.2），`VERSION` 仅用于 `game.ini` 的 SeedSwap 后端来源标记（1.11.0）。

### 转换后端（同步 SeedSwap v1.11.0）
- **NUP 转换兼容**：支持多个目录共享同一个文件项、允许包里存在未使用目录，并补齐目录 count 修复与目录树校验（PR62），可转换含共享文件项/空目录的 `.nup`（如《塞尔达传说：旷野之息》NS2 版）。
- **长动态段 / RomFS**：同步长动态段读取、RomFS 挂载路径匹配及 NRO 动态段扫描扩容（PR68）。
- **DLC 修正**：同步 `dlc_game.c` / `fixes.c` 中的 DLC 相关修复。
- **Stand-in 服务**：通过 kaiHEN Service Manager 为游戏申请原本被拒的真实服务，失败时再回退到空应答。

### PC 转换器 v1.2
- 同步 SeedSwap 1.11.0 的 `.nup` 读取规则：支持共享文件项、未使用目录、目录 count 修复和目录树校验。

### 其他
- 新增「金手指」视图：模组页可切换查看金手指，支持 `.pchtxt` 多段单独开关及 `.ips/.ips32` 写入。

## v1.0.1 (2026-12-18) — 运行期间防止息屏

### 新增
- **全程防息屏**：软件打开后在初始化阶段即禁止系统自动息屏与变暗（`appletSetAutoSleepDisabled(true)`、关闭自动休眠/变暗计时、每秒上报用户活跃），并在整个运行期间持续生效；MTP 传输、包转换、U 盘拷贝耗时较长时不会因息屏导致中断或失败。退出软件时恢复系统设置。

### 说明
- 本次仅修改 `source/plat_switch.c`，版本号升级到 1.0.1。

## v1.0.0 (2026-12-17) — 首个 SeedFusion 正式版

SeedFusion 是 SeedSwap-MTP 改名与重写后的首个正式版本。

### 新增 / 重写
- **全新触摸界面**：卡片式布局、手势滚动与拖拽、触摸按钮与弹窗、主页滚动条，重写 `ui.c` / `gfx.c`。
- **中英文界面切换**：右上角 `中 / EN` 按钮，全部界面文案本地离线切换，不联网、不调用任何在线翻译；语言选择写入 `config.ini`。
- **文件管理器**：支持 SD 卡与外接 U 盘文件的复制、移动、粘贴、新建目录与删除，全程触摸操作。
- **模组页**：统一查看、安装与移除 RomFS/LayeredFS 模组。
- **主页管理**：主页条目修复、更新提示隐藏/恢复。
- **按游戏选择语言**：库页 `ZL` 打开语言列表。
- **区域语言解锁**：内置 IPS32 区域补丁（首批《零 红蝶》）。

### 改进
- 游戏库、存档、转换页支持触摸与手势，存档覆盖前自动二次备份。
- USB 设备页在 U 盘直跑场景下体验优化；集成带 exFAT 碎片读取修复的 kaiHEN 20261208.1 + nx2-flow 整合包（独立 zip 发布）。
- 英文界面采用内置人工文案表（`source/i18n_table.c`），模板化占位符保持原格式（`%s`、`%d`、文件路径等不翻译）。

### 说明
- 本版本不含任何游戏内容、密钥或解密功能，仅用于个人合法备份。
- 数据目录继续使用 `SD:/switch/seedswap/`，兼容旧版本数据。

## 历史版本

SeedFusion v1.0.0 之前 SeedSwap-MTP 的更新记录已随旧仓库清理归档，其功能均并入 SeedFusion 1.0.0。