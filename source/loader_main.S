// SPDX-License-Identifier: GPL-2.0-only
    .section .rodata.seedfusion_loader_main, "a"
    .balign 16
    .global seedfusion_loader_main
seedfusion_loader_main:
    .incbin "loader/SeedFusionGameMain.nso"
    .global seedfusion_loader_main_end
seedfusion_loader_main_end:
