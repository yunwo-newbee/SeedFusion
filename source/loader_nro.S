// SPDX-License-Identifier: GPL-2.0-only
    .section .rodata.seedfusion_loader_nro, "a"
    .balign 16
    .global seedfusion_loader_nro
seedfusion_loader_nro:
    .incbin "loader/SeedFusionGame.nro"
    .global seedfusion_loader_nro_end
seedfusion_loader_nro_end: