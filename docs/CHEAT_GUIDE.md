# SeedFusion 金手指详细教程与命名规范（v1.1.5）

本文覆盖两类金手指：

1. **游戏内实时金手指（libinject Hub + Cheat Engine / SFCE）**：数值搜索、指针扫描、Watch/Lock、跨启动复用；
2. **Atmosphère / Lichii 原生 `.txt` 金手指**：放在 `SD:/switch/seedswap/cheats/<内容TID>/<BID>.txt`，由 SeedFusion 在游戏内解析执行。

> 安全提示：默认所有金手指（SFCE 与 native `.txt`）均为**关闭**状态；启动或读档前不会自动套用，只有你在界面里手动开启的条目才会生效。请先备份存档。

---

## 一、命名规范与命名规则

### 1. 目录规则（只读 `seedswap/cheats`）

所有金手指文件只从下面目录读取，**不会**扫描 `/atmosphere/contents/...`、`/nx2-flow/...` 等其他路径，避免串档：

```text
SD:/switch/seedswap/cheats/<内容游戏TitleID>/
```

- `<内容游戏TitleID>`：16 位十六进制内容游戏 ID，例如艾略特 `0400b6302227e000`。
- 宿主（Switch 2 Edition 外壳，例如 `0400486024dec000`）只是运行容器；SeedFusion 会把宿主 ID 映射到实际内容游戏 ID，**金手指一律保存/读取在内容游戏自己的目录**，宿主换内容游戏不会串读或覆盖。
- 旧版本误写在宿主 ID 目录的 `ce-slot*.sfce` 不会自动加载，需要时请手动移到对应内容 ID 目录。

### 2. SFCE 文件命名

```text
ce-slot1.sfce
ce-slot2.sfce
ce-slot3.sfce
ce-slot4.sfce
```

- UTF-8 文本、LF 换行，单文件 ≤ 8192 字节。
- 一个槽位文件可包含多个 `[分组名]`，每个分组是 SeedFusion「金手指内容」里一条可开关条目。

### 3. SFCE 分组命名规则

- 推荐格式：**项目 + 目标值/效果**，例如 `金币9999`、`魔法MAX`、`攻击力`、`移动速度`、`血量MAX`。
- 允许中文、英文、数字、空格、`-`、`_`；禁止 `[`、`]`、`|`、回车、换行；最多 47 字节 UTF-8。
- 同一项目修改/更新使用**相同分组名**，`add` 原地更新该分组，不覆盖其它分组。
- 不同项目必须使用不同分组名。
- 游戏内 CE 屏幕键盘只支持 `A-Z`、`0-9`、空格、`-`、`_`，建议游戏内先用英文代号（`GOLD`、`MP`、`HP`），保存后在 SeedFusion「模组 → 金手指」按 `X` 改中文名。
- rename 框留空时，新加入的 watch 使用默认标签 `[unnamed]`，可直接 `add` 保存，方便 `watch all` 后立即保存候选链。

### 4. Native `.txt` 命名规则（Atmosphère / Lichii 兼容）

```text
SD:/switch/seedswap/cheats/<内容游戏TitleID>/<BID>.txt
```

- `<BID>` 为该内容游戏当前版本的 Build ID（16 位十六进制，大小写不敏感，推荐大写），例如 `E0F3CCFAF50065AE.txt`。
- 也兼容同目录下的 `cheat_Cheats.txt`（若存在）。
- 一行一条指令，支持常规 Atmosphere/Lichii 语法（8/16/32/64 位 Load/Store、寄存器运算、条件、按键条件等）；`580F`/`580F1000`/`780F`/`640F` 指针链写法可直接使用。
- 与 SFCE 一样：`<分组名>` 会显示为可开关条目，**启动时全部关闭**，进游戏后手动开启才写入。
- 限制：Switch 2 主模块代码页为「只执行、不可读」映射（`prevent_code_reads`），当前版本可正常工作的是数据/指针类条目（如卢比、血量、弹药、魔法等）；`04000000` 代码补丁类条目在只执行代码页上可能写入失败（日志 `write fail`），后续版本处理。

---

## 二、安装与进入

1. 确认主机已安装 **kaiHEN 20261219.1**。
2. 下载 `SeedFusion-v1.1.5.zip` 解压到 SD 卡根目录，覆盖 `SD:/switch/SeedFusion.nro`（`libinject-plugin.nso` 自 v1.1.2 起未变；若你还没装过，请先按 v1.1.2 的安装包放好 `SD:/kaihen/plugins/libinject-plugin/libinject-plugin.nso`）。
3. 重启一次 Switch。
4. 在 SeedFusion「模组 → 金手指」开启游戏内实时金手指，并选择热键（默认 `L + ↓`）。
5. 启动游戏，进入有目标数值的可操作画面（存档内，数值已初始化）。
6. 按热键打开 Hub → 选择 **Cheat Engine**。

---

## 三、基础数值搜索（Value scan）

1. 记下当前数值（如金币 3660）。
2. `type` 先选 `u32`（不确定就依次试 `u8/u16/u32/u64/s32/s64/f32/f64`），`compare` 选 `= value`，输入 3660 → `First scan`（分帧扫描不卡游戏）。
3. 回游戏让数值变化，再回 CE 输入新值 → `Next scan`，重复到剩少量地址。
4. 结果里点 `use` → 输入目标值 → `write value to selected` 或 `freeze selected`（加入 Watch 并锁定）或 `watch selected`（只监视）。

---

## 四、Watch / Lock 与指针扫描

- 每行显示 `[标签]`、`lock`、地址与当前值（`P 0x...` 为指针链，`addr 0x...` 为绝对地址）、`use / set / del`。
- `lock` 勾选后持续写回设定值；取消勾选只监视。
- `delete broken`：删除解析失败/断链的行；`unfreeze all`：全部解锁；`clear watches`：清空；上限 32 条。
- **Pointer scan**：先找到真实地址，再扫描候选链；`max depth` 1–5（默认 3），`max offset` 默认 `0x4000` 可调大。
- 绝对地址每次进游戏变化，只当次有效；指针链从模块基址出发，可跨启动复用。

### `watch all` + `delete broken` 找真实指针链（推荐）

1. 第一次进游戏：Value scan 找到目标地址并选中 → Pointer scan（depth 3 / offset 0x4000）→ `find pointers`。
2. 候选链出来后点 `watch all`：全部候选加入 Watch/Lock，默认不锁定；可先在 rename 填项目名（留空则 `[unnamed]`）。
3. `Save / reuse (SFCE)` 选槽位 → `add` 保存（如 `appended [unnamed] (16 entries)`）。
4. 完全退出游戏重进，进入同一可操作画面后打开 CE。
5. 自动加载后：有效链显示 `P 0x... = 数值`，失效链显示 `P <chain broken> = ??`。
6. 点 `delete broken` 一次删掉全部断链，并把同一最终地址的多条有效链去重（只留第一条）；同一目标地址可能被扫出多条不同路径（同一锚点/不同偏移），重启后若全部仍有效，`delete broken` 也会把它们折叠成一条，避免列表里一堆同地址项。剩下的就是本次真正有效的指针链（可多重启几次确认稳定），再点 `add` 保存回 slot 文件。
7. 对保留的真实链勾选 `lock`，输入目标值点 `set`；回 Save 区用相同项目名 `add` 更新保存。
8. 以后启动游戏，`lock=1` 的真实链会自动锁定写入。

---

## 五、SFCE 保存 / 更新 / 重命名 / 删除

- `add`：只保存标签等于当前 rename 名称的 watch 行；同名更新、新名追加，不动其它分组；留空按 `unnamed`。
- `load`：立即应用该槽位已开启条目；`wipe`：清空槽位文件；启动时自动加载 4 个槽位中开启的条目。
- CE 内重命名：rename 输入新名 → 点每行旧 `[标签]` 逐个改名 → 全部改完点 `add` 原地替换旧分组；只改一部分则按新名追加。
- SeedFusion 主程序「模组 → 金手指」：`A` 开关选中分组；`Y` 全开/全关；`X` 重命名（可中文）；`-` 删除选中分组（确认后 `A` 删除，最后一条会移除空 `.sfce`）。

---

## 六、Native `.txt` 金手指使用（Atmosphère / Lichii）

1. 在 SeedFusion 里运行一次目标游戏，使 `SD:/switch/seedswap/state.ini` 记录宿主↔内容 ID 与 BID。
2. 把 `E0F3CCFAF50065AE.txt` 之类文件放到 `SD:/switch/seedswap/cheats/<内容TID>/`（不要放 `/atmosphere/contents/...` 或 `/nx2-flow/...`）。
3. 重新进入游戏，打开 Hub → Cheat Engine → **Native txt cheats (Atmosphere/Lichii)**。
4. 所有条目默认关闭，手动点开需要的条目（如 `卢比200`、`妖精弹弓 50`），关闭即停止写入。
5. 出问题先看同一面板状态行与 Console；可在 PC 端用记事本确认 BID 与文件名字母一致。

---

## 七、常见问题

- **第二遍搜索全空**：确认比较方式/新值正确；换 `u8/u16/u32/u64/s32/s64/f32/f64` 都试；部分游戏（如《怪物猎人：荒野》基础金币）有自定义加密换算，后续版本支持。
- **重启后 `<chain broken> = ??`**：候选链失效，用 `delete broken` 清理后重新扫描。
- **中文显示 `?`**：游戏内 overlay 仅英数字形，先用英文代号，再在 SeedFusion 主界面 `X` 改中文。
- **金手指 / 游戏卡顿**：v1.1.2 已关闭游戏内 SD 日志与周期 IPC/读卡轮询，若仍有卡顿请反馈具体间隔与场景。
- **32 位游戏**：当前实时金手指 overlay 为 64 位，不支持 32 位游戏。