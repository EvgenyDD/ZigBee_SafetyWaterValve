#ifndef _DEBUG_H
#define _DEBUG_H

// #include <stdarg.h>
// #include <stdio.h>
// #include <string.h>

#define int8_t int8
#define int16_t int16
#define int32_t int32
#define int64_t int64
#define uint8_t uint8
#define uint16_t uint16
#define uint32_t uint32

#define BYTE_TO_BINARY_PATTERN "%c%c%c%c%c%c%c%c"
#define BYTE_TO_BINARY(byte)       \
	(byte & 0x80 ? '1' : '0'),     \
		(byte & 0x40 ? '1' : '0'), \
		(byte & 0x20 ? '1' : '0'), \
		(byte & 0x10 ? '1' : '0'), \
		(byte & 0x08 ? '1' : '0'), \
		(byte & 0x04 ? '1' : '0'), \
		(byte & 0x02 ? '1' : '0'), \
		(byte & 0x01 ? '1' : '0')

void debug_init(void);
void print_str_n(char *s, int len);
void print_str(char *s);
void print_str_sint(char *s, int v, int radix, int endl);
void print_str_uint(char *s, unsigned int v, int radix, int endl);
unsigned short debug_poll(unsigned char task_id, unsigned short events);

#endif // _DEBUG_H