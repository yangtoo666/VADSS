/* *****************************************************************************
 ** @file : STM32N6XX_LRUN.ld
 ** @author: GPM Application Team
 ** @brief : Linker script for STM32N6XX Device from STM32N6 series
 **          2048 KBytes RAM
 **
 ** Set heap size, stack size and stack location according
 ** to application requirements.
 **
 ** Set memory bank area and size if external memory is used
 **
 ** Target : STMicroelectronics STM32
 **
 ** Distribution: The file is distributed as is, without any warranty
 ** of any kind.
 **
 *****************************************************************************
 ** @attention
 **
 ** Copyright (c) 2024 STMicroelectronics.
 ** All rights reserved.
 **
 ** This software is licensed under terms that can be found in the LICENSE file
 ** in the root directory of this software component.
 ** If no LICENSE file comes with this software, it is provided AS-IS.
 **
 ***************************************************************************** */

/* Entry Point */
ENTRY(Reset_Handler)

/* Highest address of the user mode stack */
_estack = ORIGIN(RAM) + LENGTH(RAM); /* end of "RAM" Ram type memory */
_sstack = _estack - _Min_Stack_Size;

_Min_Heap_Size = 0x200; /* required amount of heap */
_Min_Stack_Size = 0x800; /* required amount of stack */

/* Memories definition */
MEMORY
{
  /* ★ 修改1：RAM 起始地址改为 0x34000000，与 Release 对齐，释放前 1KB 空间 */
  RAM (xrw)      : ORIGIN = 0x34000000, LENGTH = 2048K
  /* ★ 修改2：NORFLASH 起始地址改为 0x70100400，与 Release 及 FSBL 跳转偏移严格对齐 */
  NORFLASH (rw)  : ORIGIN = 0x70100400, LENGTH = 31M
  EXTRAM (rw)    : ORIGIN = 0x90000000, LENGTH = 32M
}

/* Sections */
SECTIONS
{
  /* The startup code into NORFLASH memory */
  .isr_vector :
  {
    . = ALIGN(4);
    KEEP(*(.isr_vector)) /* Startup code */
    . = ALIGN(4);
  } >NORFLASH  /* ★ 修改3：从 RAM 改为 NORFLASH */

  /* The program code and other data into NORFLASH memory */
  .text :
  {
    . = ALIGN(4);
    *(.text)           /* .text sections (code) */
    *(.text*)          /* .text* sections (code) */
    *(.glue_7)         /* glue arm to thumb code */
    *(.glue_7t)        /* glue thumb to arm code */
    *(.eh_frame)
    *(.RamFunc)        /* .RamFunc sections */
    *(.RamFunc*)       /* .RamFunc* sections */
    KEEP (*(.init))
    KEEP (*(.fini))
    . = ALIGN(4);
    _etext = .;        /* define a global symbols at end of code */
  } >NORFLASH  /* ★ 修改4：从 RAM 改为 NORFLASH */

  /* Constant data into NORFLASH memory */
  .rodata :
  {
    . = ALIGN(4);
    *(.rodata)         /* .rodata sections (constants, strings, etc.) */
    *(.rodata*)        /* .rodata* sections (constants, strings, etc.) */
    . = ALIGN(4);
  } >NORFLASH  /* 已经在 NORFLASH，保持不变 */

  /* AI 权重也放到 NORFLASH */
  .ai_weights :
  {
    . = ALIGN(8);
    *streaming_dprnn_int8_stateful_qdq_data.o(.rodata .rodata*)
    . = ALIGN(8);
  } >NORFLASH  /* 已经在 NORFLASH，保持不变 */

  .ARM.extab (READONLY) :
  {
    . = ALIGN(4);
    *(.ARM.extab* .gnu.linkonce.armextab.*)
    . = ALIGN(4);
  } >NORFLASH  /* ★ 修改5：从 RAM 改为 NORFLASH */

  .ARM (READONLY) :
  {
    . = ALIGN(4);
    __exidx_start = .;
    *(.ARM.exidx*)
    __exidx_end = .;
    . = ALIGN(4);
  } >NORFLASH  /* ★ 修改6：从 RAM 改为 NORFLASH */

  .preinit_array (READONLY) :
  {
    . = ALIGN(4);
    PROVIDE_HIDDEN (__preinit_array_start = .);
    KEEP (*(.preinit_array*))
    PROVIDE_HIDDEN (__preinit_array_end = .);
    . = ALIGN(4);
  } >NORFLASH  /* ★ 修改7：从 RAM 改为 NORFLASH */

  .init_array (READONLY) :
  {
    . = ALIGN(4);
    PROVIDE_HIDDEN (__init_array_start = .);
    KEEP (*(SORT(.init_array.*)))
    KEEP (*(.init_array*))
    PROVIDE_HIDDEN (__init_array_end = .);
    . = ALIGN(4);
  } >NORFLASH  /* ★ 修改8：从 RAM 改为 NORFLASH */

  .fini_array (READONLY) :
  {
    . = ALIGN(4);
    PROVIDE_HIDDEN (__fini_array_start = .);
    KEEP (*(SORT(.fini_array.*)))
    KEEP (*(.fini_array*))
    PROVIDE_HIDDEN (__fini_array_end = .);
    . = ALIGN(4);
  } >NORFLASH  /* ★ 修改9：从 RAM 改为 NORFLASH */

  /* Used by the startup to initialize data */
  _sidata = LOADADDR(.data);

  /* Initialized data sections into "RAM" Ram type memory */
  .data :
  {
    . = ALIGN(4);
    _sdata = .;        /* create a global symbol at data start */
    *(.data)           /* .data sections */
    *(.data*)          /* .data* sections */
    . = ALIGN(4);
    _edata = .;        /* define a global symbol at data end */
  } >RAM AT> NORFLASH  /* ★ 核心修改10：运行在 RAM，但从 NORFLASH 加载 */

  .noncacheable :
  {
    . = ALIGN(8);
    __snoncacheable = .;/* create symbol for start of section */
    KEEP(*(.noncacheable))
    . = ALIGN(8);
    __enoncacheable = .; /* create symbol for end of section */
  } > RAM

  .gnu.sgstubs :
  {
    . = ALIGN(4);
    *(.gnu.sgstubs*)   /* Secure Gateway stubs */
    . = ALIGN(4);
  } >NORFLASH  /* ★ 修改11：从 RAM 改为 NORFLASH */

  /* Uninitialized data section into "RAM" Ram type memory */
  . = ALIGN(4);
  .bss :
  {
    /* This is used by the startup in order to initialize the .bss section */
    _sbss = .;         /* define a global symbol at bss start */
    __bss_start__ = _sbss;
    *(.bss)
    *(.bss*)
    *(COMMON)
    . = ALIGN(4);
    _ebss = .;         /* define a global symbol at bss end */
    __bss_end__ = _ebss;
  } >RAM

  /* User_heap_stack section, used to check that there is enough "RAM" Ram type memory left */
  ._user_heap_stack :
  {
    . = ALIGN(8);
    PROVIDE ( end = . );
    PROVIDE ( _end = . );
    . = . + _Min_Heap_Size;
    . = . + _Min_Stack_Size;
    . = ALIGN(8);
  } >RAM

  /* External RAM */
  .EXTRAM (NOLOAD) :
  {
    . = ALIGN(8);
    __sextram = .;      /* 定义 EXTRAM 起始符号 */
    *(.EXTRAM)
    *(.EXTRAM*)         /* 兼容性 */
    . = ALIGN(8);
    __eextram = .;      /* 定义 EXTRAM 结束符号 */
  } >EXTRAM

  /* Remove information from the compiler libraries */
  /DISCARD/ :
  {
    libc.a ( * )
    libm.a ( * )
    libgcc.a ( * )
  }

  .ARM.attributes 0 : { *(.ARM.attributes) }
}
