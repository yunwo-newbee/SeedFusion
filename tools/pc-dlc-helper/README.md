# SeedFusion-DLC-Tool（PC 转换器内置 DLC 组件）

SeedFusion PC 转换器 v1.5 开始，`.nup` 自带的 add-on content（DLC）会在 PC 上转出基础游戏后，由这个命令行小工具直接复用主机端同一套 `dlc_game.c / aoc.c / nsofile.c / dlcpkg.c / nup.c` 代码，追加到 `romfs.bin` 的 `__aoc/` 并修补 `exefs.nsp` 的 SDK 挂载代码，输出与 Switch 端转换 / Add Home 一致的完整游戏目录。

## 用法

```
SeedFusion-DLC-Tool.exe <游戏目录> <原版 .nup>
```

- 游戏目录：`games/<16位ID>`，至少含 `game.ini`、`exefs.nsp`、`romfs.bin`（PC 转换器基础转换产物即可）。
- 原版 `.nup`：和转换器输入的是同一个文件；工具会自己筛选属于该本体的 `.nup` 内置 DLC。
- 返回码 0 = 成功（stdout 最后输出 `DLC_OK ...`）；非 0 = 失败（stderr 输出 `DLC_ERR ...`）。
- 成功后会生成 `exefs-nodlc.nsp`（没有 DLC 时的代码备份），并把 `game.ini` 的 `romfs_size` / `dlc` 等字段更新好；不要删除 `exefs-nodlc.nsp`，主机端后续移除/追加 DLC 需要它。

## 源码

- `pc_dlc_main.c`：`wmain` 入口 + 调用 `dlc_add_many()`。
- `pc_dlc_shim.c`：Windows 下的 VFS / 日志 / 线程占位实现，把 `/...` 虚拟路径直接映射到本机路径（支持中文路径）。
- 其余核心逻辑直接复用仓库 `source/` 下与 SeedFusion 相同的 C 文件，未做改动。

## 构建（Windows，mingw-w64）

需要 devkitPro 自带的 mingw64 gcc 与 zstd 头文件/静态库（`D:\Program Files\devkitPro\msys64\mingw64\bin\gcc.exe`、`D:\Program Files\devkitPro\portlibs\switch2\include`）。

```powershell
.\build.ps1
```

脚本会把 `SeedFusion-DLC-Tool.exe` 同时复制到 `..\pc-converter\`。

许可证：GPL-2.0-only（与 SeedFusion / SeedSwap 一致）。