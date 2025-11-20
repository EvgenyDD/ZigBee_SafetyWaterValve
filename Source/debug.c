#include "debug.h"
#include "OSAL.h"
#include "hal_uart.h"
// #include <stdarg.h>
// #include <stdio.h>
// #include <string.h>
#include "hal_types.h"
#include "hal_uart.h"

#include "OnBoard.h"
#include "hal_key.h"

#include "zcl.h"

extern void zcl_app_form_network(void);

// static uint8_t data[64];
uint8_t buf[9];

// static int strcmp_(uint8_t *s1, uint8_t *s2)
// {
// 	for(;;)
// 	{
// 		if(*s1 == '\n' || *s1 == '\0') return 1;
// 		if(*s2 == '\n' || *s2 == '\0') return 1;
// 		if(*s1 != *s2) return 0;
// 		s1++;
// 		s2++;
// 	}
// }

// static void _print(const char *fmt, va_list argp)
// {
// 	if(vsprintf((char *)string, fmt, argp) > 0) // build string
// 	{
// 		const int l = strlen((char *)string);
// 		for(int i = 0; i < l; i++)
// 		{
// 			UTX0IF = 0;
// 			U0DBUF = string[i];
// 			while(!UTX0IF)
// 				;
// 			UTX0IF = 0;
// 		}
// 	}
// }

// void print(char *format, ...)
// {
// va_list argp;
// va_start(argp, format);
// _print(format, argp);
// va_end(argp);
// }

void print_str_n(char *s, int len)
{
	for(int i = 0; i < len; i++)
	{
		UTX0IF = 0;
		U0DBUF = s[i];
		while(!UTX0IF)
			;
		UTX0IF = 0;
	}
}

void print_str(char *s)
{
	char *ps = s;
	while(*ps != '\0')
		ps++;
	print_str_n(s, ps - s);
}

static void reverse(char str[], int length)
{
	int start = 0;
	int end = length - 1;
	while(start < end)
	{
		char temp = str[start];
		str[start] = str[end];
		str[end] = temp;
		end--;
		start++;
	}
}

static void itoa_u(uint32_t num, char *str, int base)
{
	int i = 0;
	bool isNegative = false;
	if(num == 0)
	{
		str[i++] = '0';
		str[i] = '\0';
		return;
	}
	while(num != 0)
	{
		int rem = num % base;
		str[i++] = (rem > 9) ? (rem - 10) + 'a' : rem + '0';
		num = num / base;
	}
	if(isNegative) str[i++] = '-';
	str[i] = '\0';
	reverse(str, i);
}
static void itoa_i(int32_t num, char *str, int base)
{
	int i = 0;
	bool isNegative = false;
	if(num == 0)
	{
		str[i++] = '0';
		str[i] = '\0';
		return;
	}
	if(num < 0 && base == 10)
	{
		isNegative = true;
		num = -num;
	}
	while(num != 0)
	{
		int rem = num % base;
		str[i++] = (rem > 9) ? (rem - 10) + 'a' : rem + '0';
		num = num / base;
	}
	if(isNegative) str[i++] = '-';
	str[i] = '\0';
	reverse(str, i);
}

static void print_sint(int32_t v, int radix)
{
	itoa_i(v, (char *)&buf[0], radix);
	print_str((char *)buf);
	print_str_n(" ", 1);
}
static void print_uint(uint32_t v, int radix)
{
	itoa_u(v, (char *)&buf[0], radix);
	print_str((char *)buf);
	print_str_n(" ", 1);
}

void print_str_sint(char *s, int v, int radix, int endl)
{
	char *ps = s;
	while(*ps != '\0')
		ps++;
	print_str_n(s, ps - s);
	print_sint(v, radix);
	if(endl) print_str_n("\n", 1);
}
void print_str_uint(char *s, unsigned int v, int radix, int endl)
{
	char *ps = s;
	while(*ps != '\0')
		ps++;
	print_str_n(s, ps - s);
	if(radix == 16) print_str_n(" x", 2);
	print_uint(v, radix);
	if(endl) print_str_n("\n", 1);
}

#include "AssocList.h"
#include "nwk_globals.h"
#include "nwk_util.h"

static void ttt(void)
{
	for(int i = 0; i < NWK_MAX_DEVICES; i++)
	{
		if(AssociatedDevList[i].shortAddr != ASSOC_INDEX_NOT_FOUND)
		{
			print_str_uint("-", i, 10, 0);
			print_str_uint("sa", AssociatedDevList[i].shortAddr, 16, 0);
			print_str_uint("ai", AssociatedDevList[i].addrIdx, 16, 0);
			print_str_uint("nr ", AssociatedDevList[i].nodeRelation, 10, 0);
			print_str_uint("ds ", AssociatedDevList[i].devStatus, 10, 0);
			print_str_uint("ac ", AssociatedDevList[i].assocCnt, 16, 0);
			print_str_uint("age ", AssociatedDevList[i].age, 10, 0);
			print_str_uint("tc ", AssociatedDevList[i].timeoutCounter, 10, 0);
			print_str_uint("kar ", AssociatedDevList[i].keepaliveRcv, 10, 1);

			print_str_uint("\tedcfg ", AssociatedDevList[i].endDev.endDevCfg, 16, 0);
			print_str_uint("dto ", AssociatedDevList[i].endDev.deviceTimeout, 16, 1);

			print_str_uint("\ttxc ", AssociatedDevList[i].linkInfo.txCounter, 10, 0);
			print_str_uint("txco ", AssociatedDevList[i].linkInfo.txCost, 10, 0);
			print_str_uint("lqi ", AssociatedDevList[i].linkInfo.rxLqi, 10, 0);
			print_str_uint("iksn ", AssociatedDevList[i].linkInfo.inKeySeqNum, 10, 0);
			print_str_uint("ifc ", AssociatedDevList[i].linkInfo.inFrmCntr, 10, 0);
			print_str_uint("txf ", AssociatedDevList[i].linkInfo.txFailure, 10, 1);
		}
	}
	print_str("\n");
}

void debug_init(void)
{
	// halUARTCfg_t cfg;
	// cfg.configured = TRUE;
	// cfg.baudRate = HAL_UART_BR_115200;
	// cfg.flowControl = FALSE;
	// cfg.flowControlThreshold = 48; // this parameter indicates number of bytes left before Rx Buffer reaches maxRxBufSize
	// cfg.idleTimeout = 10;		   // this parameter indicates rx timeout period in millisecond
	// cfg.rx.maxBufSize = 0;
	// cfg.tx.maxBufSize = 128;
	// cfg.intEnable = TRUE;
	// cfg.callBackFunc = NULL;
	// HalUARTInit();
	// return HalUARTOpen(UART_PORT, &cfg) == HAL_UART_SUCCESS ? 0 : 1;
	CLKCONCMD = CLKCONSTA & 0xB8; // clock control
	while(CLKCONSTA & 0x40)
		;

	PERCFG &= ~0x01; // Alernative 1 selected for UART0 peripheral.
	P0SEL |= 0x0C;	 // P0.2 and P0.3 peripheral mode enabled.
	U0CSR |= 0xC0;	 // UART mode selected for USART0.
	U0UCR |= 0x00;	 // H/w flow control disabled
	U0GCR |= 0x0B;
	U0BAUD = 0xD8; // Baud rate set to 115200 bps
}

static void print_info(void)
{
	extern uint8 aExtendedAddress[Z_EXTADDR_LEN];
	print_str("IEEE:");
	for(int8 i = Z_EXTADDR_LEN; i >= 0; i--)
		print_uint(aExtendedAddress[i], 16);
	print_str_n("\n", 1);
	if(_NIB.nwkPanId != INVALID_NODE_ADDR)
		print_str_uint("PAN ID:", _NIB.nwkPanId, 16, 1);
	else
		print_str("PAN ID absent\n");
}

uint16_t debug_poll(uint8_t task_id, uint16_t events)
{
	uint8_t rx;
	if(U0CSR & (1 << 2))
	{
		rx = U0DBUF;
		// print_str_n("-- rx --", 9);
		// print_str_n((char *)&rx, 1);
		// print_str_n("\n", 1);

		if(rx == 'a')
			ttt();
		else if(rx == 'i')
			print_info();
		else if(rx == 'f')
			zcl_app_form_network();
	}

	osal_start_timerEx(task_id, 1, 100);
	return 0;
}
