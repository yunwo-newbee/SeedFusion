// SPDX-License-Identifier: GPL-2.0-only
    .section .rodata.seedfusion_overlay_nso, "a"
    .balign 16
    .global seedfusion_overlay_nso
seedfusion_overlay_nso:
    .incbin "overlay/cheat-overlay.nso"
    .global seedfusion_overlay_nso_end
seedfusion_overlay_nso_end: