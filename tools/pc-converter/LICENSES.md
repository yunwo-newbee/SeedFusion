# SeedFusion Licenses and Third-Party Components

## Project
- **SeedFusion** — GPL-2.0-only (full license text in `LICENSE` in this archive; source: https://github.com/yunwo-newbee/SeedFusion)

## Third-party libraries and upstream projects
| Component | License | Usage / What SeedFusion uses | Source |
|---|---|---|---|
| **SeedSwap** | GPL-2.0 | Conversion backend and library format origin (aligned with SeedSwap 1.10.1) | https://github.com/Hinoaaaaaf212/SeedSwap |
| **libhaze** | GPL-2.0 | MTP protocol responder | https://github.com/neofaucheur/libhaze |
| **libinject** | MIT | In-game overlay host (Hub, ImGui UI, HID hooks, config ABI), modified for NVN swapchain capture, L + Down default hotkey and the built-in Cheat Engine tab | https://github.com/Doofenshmirtz-Homebrew-Incorporated/libinject |
| **Dear ImGui** | MIT | Widgets rendered inside the libinject in-game Hub (vendored by libinject) | https://github.com/ocornut/imgui |
| **libnx** | ISC / Zlib | Switch system service wrappers | https://github.com/switchbrew/libnx |
| **libounce** | Provided with kaiHEN; see upstream notices | Switch 2 runtime, graphics/input init | https://github.com/ouncebrew |
| **kaiHEN** | GPL-2.0 | Runtime; the 20261208.1 base comes from SeanHeuc/kaihen, upstream ouncebrew/kaihen. This project modifies `usbms/usbms.c` to fix fragmented exFAT reads | https://github.com/SeanHeuc/kaihen ; https://github.com/ouncebrew/kaihen |
| **nx2-flow** | GPL-2.0 / MIT (see upstream repository) | RomFS redirection (the nx2-flow fork package is based on kaiHEN 20261208.1) | https://github.com/Olmectron/nx2-flow |
| **FatFs** | FatFs License | FAT32 / exFAT filesystem access | http://elm-chan.org/fsw/ff/ |
| **zstd** (with zstd-zbic) | BSD-3-Clause / MIT | Decompressing zstd blocks in NSP / NUP packages | https://github.com/facebook/zstd |
| **zlib** | Zlib | Compression and checksum helpers | https://zlib.net |
| **json-c** | MIT | Parsing game metadata and external manifests | https://github.com/json-c/json-c |
| **stb_image / stb_image_write** | MIT / Public Domain | Icon decoding and re-encoding | https://github.com/nothings/stb |
| **Ubuntu font / Microsoft YaHei** | Their respective font licenses | Build-time only: pre-rendered into an 8-bit alpha font atlas; no font files are distributed with the software | — |
| **devkitPro / devkitA64 / portlibs** | Their respective licenses | Toolchain and runtime libraries | https://devkitpro.org |

## Notes
- This project is released under GPL-2.0-only. If you redistribute builds of this software, keep this license, the licenses and source links of upstream projects, and comply with GPL-2.0.
- `kaiHEN-20261208.1-hen-main-exfat-fix.zip` in Releases is a single modified binary of kaiHEN (GPL-2.0), distributed under GPL-2.0; for corresponding source, refer to the upstream repositories (SeanHeuc/kaihen, ouncebrew/kaihen) and the `usbms/usbms.c` change described in this project's repository.
- All third-party components remain the property of their respective authors. This project is not affiliated with Nintendo and contains no game content, keys, or decryption functionality.
