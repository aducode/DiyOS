#include "type.h"
#ifndef _DIYOS_KLIB_H
#define _DIYOS_KLIB_H
//klib.asm中的汇编函数
extern void _hlt();
extern void _clean(int top, int left, int bottom, int right);

//color
#define COLOR_GREEN		0x02
#define COLOR_RED		0x04
#define COLOR_YELLOW		0x06
#define COLOR_LIGHT_WHITE	0x07
#define	COLOR_WHITE		0x0F
#define COLOR_SYS_ERROR		0x74
extern void _disp_str(char * msg, int row, int column, u8 color);
extern void _strcpy(char *p_dst, char * p_src);
extern void * _memcpy(void * dest, void * src, int size);
extern void _memset(void * dest, char ch, int size);
extern void _out_byte(u16 port, u8 value);
extern void _out_word(u16 port, u16 value);
extern void _port_read(u16 port, void* buf, int n);
extern void _port_write(u16 port, void*buf, int n);
extern u8 _in_byte(u16 port);
extern int  _disable_irq(int irq_no);
extern void _enable_irq(int irq_no);
extern void _disable_int();
extern void _enable_int();
extern u32  _save_flags_cli();
extern void _restore_flags(u32 flags);
#endif
