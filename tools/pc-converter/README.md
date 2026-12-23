# PC 端转换器 · SeedFusion PC 转换器 v1.6（独立版，内置 Python）

把 `.nup` 包、**NS1 加密游戏包**（`.nsp / .nsz / .xci / .xcz`）或已解包的明文 dump
**在电脑上**转成 SeedFusion / SeedSwap 能跑的游戏目录，省掉「在主机上转几个小时」这一步。

```
games/<title id>/
    exefs.nsp      代码镜像（宿主 NPDM + 游戏 META；有 DLC 时已修补挂载代码）
    romfs.bin      游戏数据（标准 RomFS 镜像，边解压边写；.nup 自带 DLC 追加在 __aoc/）
    exefs-nodlc.nsp  有内置 DLC 时生成的无 DLC 代码备份（保留，主机端移除 DLC 会用到）
    game.ini       库信息（名字 / 发行商 / 版本 / needs_temp / 存档大小 / DLC 记录）
    control.nacp   有就带上（NS1 包会写出）
    icon.jpg       有就带上（自动缩到 256×256）
```

转完把整个 `games` 拷到卡上或盘上：

- **SD 卡**：`SD:/switch/seedswap/games/<id>`
- **U 盘**：`<盘根>/games/<id>`——就是 SeedFusion「U盘」页认的那一层

> **只支持标准游戏目录**：不生成 `exefs/` 解包目录，也不支持 NX2-FLOW 的模块 / 映射结构。

## v1.6 新增：NS1 包（NSP / NSZ / XCI / XCZ）

- `.nsp / .nsz / .xci / .xcz` 由随包附带的 `SeedFusion-NSP-Tool.exe` 转换；它直接复用
  SeedFusion 主机端 `source/` 里的 C 转换后端，支持 NSP/NSZ/XCI/XCZ 解密、NCZ 解压、
  exefs/romfs/protected 处理，以及主机端 v1.0.5 ~ v1.0.9 的转换修复：
  - 《雷顿教授与蒸汽新世界》等 NS1 借壳启动修复：识别临时存储需求并在 `game.ini`
    写入 `needs_temp=1`，同时执行主机端同一套代码修补（fixes / 语言 / 版本号 / 兼容字）。
  - `game.ini` 写入存档大小、临时存储需求等，主机端 stand-in 按新方案从 SD 卡读写存档。
- **prod.keys**：NS1 包通常是加密的，转换器会读取自己目录下的 `prod.keys`。把主机的
  `prod.keys` 放到 `SeedSwap转换器.pyw` / `启动转换器.bat` 同一目录即可；命令行可用
  `--keys` 指定路径。`.nup` 不需要密钥。
- **压缩包不含任何密钥文件**（`prod.keys` / `title.keys` 等）；请勿把自己放入密钥后的
  文件夹再分享出去。

## 环境（脱离环境，自带 Python）

Release 里的 `SeedFusion-PC-Converter-v1.6.zip` 解压后是一个完整文件夹：

```
SeedFusion-PC-Converter-v1.6/
    启动转换器.bat          ← 双击这个启动图形界面
    SeedSwap转换器.pyw      ← 转换器本体（纯 Python 标准库）
    SeedFusion-DLC-Tool.exe ← 内置 .nup 自带 DLC 的小工具（源码见 ../pc-dlc-helper）
    SeedFusion-NSP-Tool.exe ← NS1 包（NSP/NSZ/XCI/XCZ）转换工具（源码见 ../pc-nsp-helper）
    使用说明.txt
    python/                 ← 内置 Python 3.15.2 运行时（含 tkinter、compression.zstd、Pillow）
```

- 电脑上**不需要安装 Python**，也不依赖环境变量或注册表；整个文件夹可拷到别的 Windows 电脑直接用。
- 命令行请用内置解释器：`python\python.exe "SeedSwap转换器.pyw" ...`。
- `SeedFusion-DLC-Tool.exe`、`SeedFusion-NSP-Tool.exe` 必须和 `SeedSwap转换器.pyw` 在同一目录。

## 图形界面

1. 双击 `启动转换器.bat`。
2. 「1. 输入」选择：
   - 「.nup 包」：选 `.nup`（不需要密钥）；
   - 「.nsp / .nsz / .xci / .xcz（NS1，需 prod.keys）」：先把 `prod.keys` 放进本目录，再选游戏包；
   - 「解包目录」：指向含 `exefs/` 和 `romfs/` 的文件夹。
3. 标题 / 发行商 / 版本会自动读出来，可以手改；一个包里有多份本体时用「标题」下拉换。
4. 「3. 输出位置」选 **U 盘**（`<盘根>/games/<id>`）、**SD 卡**（`switch/seedswap/games/<id>`）
   或普通文件夹。右边两个勾：**覆盖已有同名游戏**、**转换后自校验（结构 + 哈希）**。
5. 「开始转换」。有进度条和日志，结束会弹窗告诉目录；中途「取消」不会留下半成品。

## 命令行（批量）

```bat
python\python.exe "SeedSwap转换器.pyw" --list --nup a.nup
python\python.exe "SeedSwap转换器.pyw" --nup a.nup --out-root E:\ --layout usb --overwrite
python\python.exe "SeedSwap转换器.pyw" --list --nsp game.nsp
python\python.exe "SeedSwap转换器.pyw" --nsp game.nsp --out-root E:\ --layout usb --overwrite
python\python.exe "SeedSwap转换器.pyw" --nsp game.xci --keys D:\keys\prod.keys --out-root E:\
python\python.exe "SeedSwap转换器.pyw" --dump D:\dump\game --out-root E:\ --layout sd
```

| 参数 | 作用 |
|---|---|
| `--nsp 文件` | NS1 包（`.nsp/.nsz/.xci/.xcz`），默认读取转换器目录的 `prod.keys` |
| `--keys 文件` | 指定 `prod.keys` 路径（默认 `转换器目录/prod.keys`） |
| `--layout usb` | 写到 `<root>/games/<id>` |
| `--layout sd` | 写到 `<root>/switch/seedswap/games/<id>` |
| `--layout dir` | 写到 `<root>/<id>` |
| `--name` / `--publisher` / `--version` / `--version-code` | 覆盖自动读出来的信息 |
| `--title-index N` | 包里有多份本体时选第 N 个（`--nsp` 时为程序序号，先用 `--list` 看） |
| `--host-npdm f` | 换一个宿主 NPDM（仅 `.nup` / dump） |
| `--no-verify` | 写完不跑结构 / 哈希自校验（仅 `.nup` / dump） |
| `--overwrite` | 覆盖已有同名游戏 |

## 版本记录

- **v1.6**：支持 NS1 加密包 `.nsp / .nsz / .xci / .xcz`（新增 `SeedFusion-NSP-Tool.exe`，复用主机端
  `source/` C 转换后端，含雷顿教授 `needs_temp` 等 v1.0.5~v1.0.9 修复）；转换器目录读取 `prod.keys`，包内不带密钥。
- **v1.5**：支持 `.nup` 自带 DLC 内置到 `romfs.bin/__aoc/` 并同步修补 `exefs.nsp`（新增 `SeedFusion-DLC-Tool.exe`）；空间检查计入 DLC。
- **v1.4**：取消 NX2-FLOW 相关功能（只输出标准游戏目录，不生成 `exefs/` 解包目录）；脱离环境，自带 Python 3.15.2 运行时。
- **v1.3**：曾加入“解压 exefs.nsp 以适配 nx2-flow”选项——已取消。
- **v1.2**：对齐 SeedSwap 1.11.0 的 `.nup` 读取规则。
- **v1.1**：转换后自校验；界面加“转换后自校验”勾选，命令行 `--no-verify`。

## 它自己会做的检查

- `.nup`：文件头与每个文件条目的 SHA-256 都校验，包损坏直接报错；写完后按宿主读法校验目录链、兄弟链、哈希查找。
- NS1 包：复用主机端 pkg/ncz 解密与解压校验，先写临时目录，成功后才移动到目标目录；失败/取消不留半成品。
- 写之前先看目标盘剩余空间，不够就拦下来。

## 做不到的事（和主机端一致）

- `.nup` 与明文 dump 仍走原有纯 Python 流程（不做主机端 fixes / compat_words）；需要这些修复的请用 `.nsp`（走 C 后端）。
- 不拆独立 DLC 目录；`.nup` 自带 addon 会内置，单独下载的 NSP DLC 仍在主机端「添加 DLC」。
- 「添加进主页」仍然要在主机上做。
- 不支持 NX2-FLOW 的模块/目录结构。

## 许可与声明

与本仓库同许可 **GPL-2.0**。只用于你自己合法备份的游戏；本目录不含任何游戏内容，也不含任何密钥。
内置 Python 运行时（`python/`，仅随 Release 压缩包分发）按 PSF License 分发，许可证见 `python/LICENSE.txt`。

English: a Windows GUI/CLI tool (bundled standalone Python runtime) that converts a `.nup`,
an encrypted NS1 package (`.nsp/.nsz/.xci/.xcz`, needs `prod.keys` in the converter folder)
or an unpacked plaintext dump into `games/<title id>/` (`exefs.nsp` + `romfs.bin` + `game.ini`
+ optional `control.nacp` / `icon.jpg`) on the PC. Standard game folder only - no NX2-FLOW
module / `exefs/` folder is produced. Copy the resulting `games` folder to
`SD:/switch/seedswap/games/` or `<drive>/games/`. The release zip contains no keys.
