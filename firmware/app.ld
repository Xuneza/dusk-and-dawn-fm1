/* SPDX-License-Identifier: MPL-2.0
 * NOCTURNE-1 Linker Script for M-VAVE FM-1 (JieLi AC791N / pi32v2)
 * Based on felucca-bsp memory map.
 *
 * Memory Layout:
 *   XIP     0x02000120 .. 0x0208E0DC  (568 KB code + const tables, run in place)
 *   RAMTEXT 0x01C00000 .. 0x01C06000  (24 KB flash RAM routines, PC-guarded)
 *   (0x01C07F00..0x01C07FFF reserved for crt0 boot status dump)
 *   RAM     0x01C08000 .. 0x01C20000  (96 KB .data + .bss)
 *   POOL    0x01C20000 .. 0x01C74000  (336 KB large static buffers: 240x240 framebuffer + stereo delay)
 *   GUARD0  0x01C74000 .. 0x01C740FF  (256 B stack write guard)
 *   USTACK  0x01C74100 .. 0x01C7A000  (24 KB user/main stack)
 *   GUARD1  0x01C7A000 .. 0x01C7A0FF  (256 B ISR stack write guard)
 *   SSTACK  0x01C7A100 .. 0x01C7C000  (8 KB supervisor/ISR stack)
 *   NOINIT  0x01C7C000 .. 0x01C7FD50  (crash record & boot-loop guard)
 *   RESVD   0x01C7FD50 .. 0x01C7FFFF  (boot info, mailbox, vector table; write-locked)
 */
MEMORY
{
    XIP     (rx)  : ORIGIN = 0x02000120, LENGTH = 0x8DFBC
    RAMTEXT (rwx) : ORIGIN = 0x01C00000, LENGTH = 0x6000
    RAM     (rwx) : ORIGIN = 0x01C08000, LENGTH = 96K
    POOL    (rw)  : ORIGIN = 0x01C20000, LENGTH = 336K
    NOINIT  (rw)  : ORIGIN = 0x01C7C000, LENGTH = 0x3D50
}

SECTIONS
{
    .text : {
        KEEP(*(.text.crt0))
        *(.text*)
        *(.rodata*)
        . = ALIGN(4);
        _etext = .;
    } > XIP

    .ram_text : {
        _rt_start = .;
        KEEP(*(.ram_text*))
        . = ALIGN(4);
        _c1_start = .;
        KEEP(*(.c1_text*))
        . = ALIGN(4);
        _c1_end = .;
        _rt_end = .;
    } > RAMTEXT AT > XIP
    _rt_load = LOADADDR(.ram_text);

    .data : {
        . = ALIGN(4);
        _data_start = .;
        *(.data*)
        *(.sdata*)
        . = ALIGN(4);
        _data_end = .;
    } > RAM AT > XIP
    _data_load = LOADADDR(.data);

    .bss (NOLOAD) : {
        _bss_start = .;
        *(.bss*)
        *(.sbss*)
        *(COMMON)
        . = ALIGN(4);
        _bss_end = .;
    } > RAM

    .pool (NOLOAD) : {
        _pool_start = .;
        *(.pool*)
        . = ALIGN(4);
        _pool_end = .;
    } > POOL

    .noinit (NOLOAD) : {
        *(.noinit*)
    } > NOINIT

    _guard0     = 0x01C74000;
    _ustack_lo  = 0x01C74100;
    _ustack_top = 0x01C7A000;
    _guard1     = 0x01C7A000;
    _sstack_lo  = 0x01C7A100;
    _sstack_top = 0x01C7C000;

    /DISCARD/ : {
        *(.comment)
        *(.note*)
    }
}
