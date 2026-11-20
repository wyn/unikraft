#include <uk/arch/limits.h>
#include <uk/plat/common/common.lds.h>

OUTPUT_FORMAT("elf64-littleriscv")
OUTPUT_ARCH(riscv)

PHDRS
{
	text PT_LOAD FLAGS(PHDRS_PF_RX);
	rodata PT_LOAD FLAGS(PHDRS_PF_R);
	data PT_LOAD FLAGS(PHDRS_PF_RW);
	tls PT_TLS;
	tls_load PT_LOAD FLAGS(PHDRS_PF_RW);
	stack PT_GNU_STACK FLAGS(PHDRS_PF_RW);
}

SECTIONS
{
	. = 0x10000;

	_base_addr = .;
	_text = .;
	.text :
	{
		*(.text.boot)
		*(.text)
		*(.text.*)
	} :text
	. = ALIGN(__PAGE_SIZE);
	_etext = .;

	. = ALIGN(__PAGE_SIZE);
	_rodata = .;
	.rodata :
	{
		*(.rodata)
		*(.rodata.*)
		*(.srodata)
		*(.srodata.*)
	} :rodata

	EXCEPTION_SECTIONS
	CTORTAB_SECTION
	INITTAB_SECTION
	EVENTTAB_SECTION

	. = ALIGN(8);
	_ctors = .;
	.preinit_array :
	{
		PROVIDE_HIDDEN(__preinit_array_start = .);
		KEEP(*(.preinit_array))
		PROVIDE_HIDDEN(__preinit_array_end = .);
	} :rodata
	.init_array :
	{
		PROVIDE_HIDDEN(__init_array_start = .);
		KEEP(*(SORT_BY_INIT_PRIORITY(.init_array.*)))
		KEEP(*(.init_array))
		PROVIDE_HIDDEN(__init_array_end = .);
	} :rodata
	_ectors = .;
	_erodata = .;

	TLS_SECTIONS

	. = ALIGN(__PAGE_SIZE);
	_data = .;
	.data :
	{
		*(.data)
		*(.data.*)
		*(.sdata)
		*(.sdata.*)
	} :data
	_edata = .;

	. = ALIGN(__PAGE_SIZE);
	__bss_start = .;
	.bss :
	{
		*(.bss)
		*(.bss.*)
		*(.sbss)
		*(.sbss.*)
		*(COMMON)
		. = ALIGN(__PAGE_SIZE);
	} :data

	. = ALIGN(__PAGE_SIZE);
	_pvm_ramfs_start = .;
	.pvm_ramfs :
	{
		KEEP(*(.pvm_ramfs))
	} :data
	_pvm_ramfs_end = .;

	. = ALIGN(__PAGE_SIZE);
	.uk_bootinfo :
	{
		KEEP(*(.uk_bootinfo))
	} :data

	_end = .;

	.comment 0 : { *(.comment) }
	DEBUG_SYMBOLS
	DISCARDS
}
