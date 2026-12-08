/* starlight-codi: STM32L4R9AI application linked behind the stock IAP bootloader.
 * The bootloader occupies 0x08000000-0x0807FFFF and is never written.
 * RAM layout: frame buffer 1 at the start of SRAM, data and bss after it, the
 * initial stack pointer just below 0x20060000 (same 128 KB block as the stock
 * application's 0x2005F780), frame buffer 2 from 0x20060000. */
ENTRY(Reset_Handler)

_estack = 0x2005F800;
_Min_Stack_Size = 0x4000;

MEMORY
{
  FLASH (rx)  : ORIGIN = 0x08080000, LENGTH = 0x00180000
  FB1   (rw)  : ORIGIN = 0x20000000, LENGTH = 0x0003ED00
  RAM   (rwx) : ORIGIN = 0x2003ED00, LENGTH = 0x0001CB00
  STACK (rw)  : ORIGIN = 0x2005B800, LENGTH = 0x00004000
  FB2   (rw)  : ORIGIN = 0x20060000, LENGTH = 0x00040000
}

SECTIONS
{
  .isr_vector :
  {
    . = ALIGN(4);
    KEEP(*(.isr_vector))
    . = ALIGN(4);
  } >FLASH

  .text :
  {
    . = ALIGN(4);
    *(.text) *(.text*) *(.glue_7) *(.glue_7t) *(.eh_frame)
    KEEP(*(.init)) KEEP(*(.fini))
    . = ALIGN(4);
    _etext = .;
  } >FLASH

  .rodata :
  {
    . = ALIGN(4);
    *(.rodata) *(.rodata*)
    . = ALIGN(4);
  } >FLASH

  .ARM.extab : { *(.ARM.extab* .gnu.linkonce.armextab.*) } >FLASH
  .ARM : { __exidx_start = .; *(.ARM.exidx*) __exidx_end = .; } >FLASH

  .preinit_array : { PROVIDE_HIDDEN(__preinit_array_start = .); KEEP(*(.preinit_array*)) PROVIDE_HIDDEN(__preinit_array_end = .); } >FLASH
  .init_array : { PROVIDE_HIDDEN(__init_array_start = .); KEEP(*(SORT(.init_array.*))) KEEP(*(.init_array*)) PROVIDE_HIDDEN(__init_array_end = .); } >FLASH
  .fini_array : { PROVIDE_HIDDEN(__fini_array_start = .); KEEP(*(SORT(.fini_array.*))) KEEP(*(.fini_array*)) PROVIDE_HIDDEN(__fini_array_end = .); } >FLASH

  _sidata = LOADADDR(.data);

  .data :
  {
    . = ALIGN(4);
    _sdata = .;
    *(.data) *(.data*) *(.RamFunc) *(.RamFunc*)
    . = ALIGN(4);
    _edata = .;
  } >RAM AT> FLASH

  .bss (NOLOAD) :
  {
    . = ALIGN(4);
    _sbss = .;
    __bss_start__ = _sbss;
    *(.bss) *(.bss*) *(COMMON)
    . = ALIGN(4);
    _ebss = .;
    __bss_end__ = _ebss;
  } >RAM

  ._user_heap (NOLOAD) :
  {
    . = ALIGN(8);
    PROVIDE(end = .);
    PROVIDE(_end = .);
  } >RAM

  .framebuffer (NOLOAD) :
  {
    . = ALIGN(8);
    *(.framebuffer)
  } >FB1

  .framebuffer2 (NOLOAD) :
  {
    . = ALIGN(8);
    *(.framebuffer2)
  } >FB2

  ._stack (NOLOAD) :
  {
    . = . + _Min_Stack_Size;
  } >STACK

  /DISCARD/ : { libc.a(*) libm.a(*) libgcc.a(*) }
  .ARM.attributes 0 : { *(.ARM.attributes) }
}
