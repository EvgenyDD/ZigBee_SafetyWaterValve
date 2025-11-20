#include "OnBoard.h"
#include "DebugTrace.h"
#include "MT.h"
#include "MT_SYS.h"
#include "OSAL.h"
#include "ZComDef.h"
#include "ZGlobals.h"
#include "hal_adc.h"
#include "hal_key.h"
#include "hal_lcd.h"
#include "hal_led.h"
#include "hal_mcu.h"
#include "hal_timer.h"
#include "mac_radio_defs.h"

// Task ID not initialized
#define NO_TASK_ID 0xFF

// Minimum length RAM "pattern" for Stack check
#define MIN_RAM_INIT 12

#if defined MAKE_CRC_SHDW
#pragma location = "CRC_SHDW"
const CODE uint16 _crcShdw = 0xFFFF;
#pragma required = _crcShdw

#elif !defined MT_UBL_FUNC

#pragma location = "LOCK_BITS_ADDRESS_SPACE"
__no_init uint8 _lockBits[16];
#pragma required = _lockBits

#if defined ZCL_KEY_ESTABLISH
#include "zcl_cert_data.c"
#else
#pragma location = "IEEE_ADDRESS_SPACE"
__no_init uint8 _nvIEEE[Z_EXTADDR_LEN];
#pragma required = _nvIEEE
#endif

#pragma location = "RESERVED_ADDRESS_SPACE"
__no_init uint8 _reserved[1932];
#pragma required = _reserved
#endif

// 64-bit Extended Address of this device
uint8 aExtendedAddress[8];

/*********************************************************************
 * @fn      ChkReset()
 * @brief   Check reset bits - if reset cause is unknown, assume a
 *          brown-out (low power), assume batteries are not reliable,
 *          hang in a loop and sequence through the LEDs.
 *********************************************************************/
void ChkReset(void)
{
	uint8 rib;

	// Isolate reset indicator bits
	rib = SLEEPSTA & LRESET;

	if(rib == RESETPO)
	{
		// Put code here to handle Power-On reset
	}
	else if(rib == RESETEX)
	{
		// Put code here to handle External reset
	}
	else if(rib == RESETWD)
	{
		// Put code here to handle WatchDog reset
	}
	else // Unknown reason - not expected.
	{
		HAL_ASSERT(0);
	}
}

/*********************************************************************
 * @brief   Check voltage and notify the callback of the status
 * @return  TRUE  - The voltage is good for NV writing
 *          FALSE - The voltage is not high enough for NV writing
 *********************************************************************/
bool OnBoard_CheckVoltage(void)
{
	uint8 voltageMeasured;
	uint8 howGood;

	voltageMeasured = HalAdcCheckVddRaw();

	if(voltageMeasured > VDD_MIN_GOOD)
	{
		howGood = VOLT_LEVEL_GOOD;
	}
	else if(voltageMeasured > VDD_MIN_NV)
	{
		howGood = VOLT_LEVEL_CAUTIOUS;
	}
	else
	{
		howGood = VOLT_LEVEL_BAD;
	}

	return (howGood > VOLT_LEVEL_BAD);
}

/*********************************************************************
 * @fn      OnBoard_stack_used
 *
 * @brief   Runs through the stack looking for touched memory.
 *
 * @return  Maximum number of bytes used by the stack.
 *********************************************************************/
uint16 OnBoard_stack_used(void)
{
	uint8 const *ptr;
	uint8 cnt = 0;

	for(ptr = CSTACK_END; ptr > CSTACK_BEG; ptr--)
	{
		if(STACK_INIT_VALUE == *ptr)
		{
			if(++cnt >= MIN_RAM_INIT)
			{
				ptr += MIN_RAM_INIT;
				break;
			}
		}
		else
		{
			cnt = 0;
		}
	}

	return (uint16)(CSTACK_END - ptr + 1);
}

uint16 Onboard_rand(void)
{
	return (MAC_RADIO_RANDOM_WORD());
}

/*********************************************************************
 * @brief    Delay wait
 * @param   uint16 - time to wait
 *********************************************************************/
void Onboard_wait(uint16 timeout)
{
	while(timeout--)
	{
		asm("NOP");
		asm("NOP");
		asm("NOP");
	}
}

__near_func void Onboard_soft_reset(void)
{
	HAL_DISABLE_INTERRUPTS();
	// Abort all DMA channels to insure that ongoing operations do not
	// interfere with re-configuration.
	DMAARM = 0x80 | 0x1F;
	asm("LJMP 0x0");
}

#if defined MT_UBL_FUNC
#if !defined UBL_RC_IMG_PG_BEG
#define UBL_RC_IMG_PG_BEG (HAL_SB_CRC_ADDR / HAL_FLASH_PAGE_SIZE)
#endif
#if !defined UBL_MD_PG_OFFSET
#define UBL_MD_PG_OFFSET (HAL_SB_CRC_ADDR % HAL_FLASH_PAGE_SIZE + 2)
#endif
#if !defined UBL_ADDR
#define UBL_MD_ADDR (HAL_SB_CRC_ADDR + 2)
#endif

/*********************************************************************
 * @param   pBuf - Pointer to the received MT buffer.
 * @return  MT_RPC_ERR_COMMAND_ID if the MT command is not MT_UBL_ERASE.
 *********************************************************************/
uint8 MT_UblCommandProcessing(uint8 *pBuf);
uint8 MT_UblCommandProcessing(uint8 *pBuf)
{
	if(pBuf[MT_RPC_POS_CMD1] == MT_UBL_ERASE)
	{
		uint16 crc[2];
		HalFlashRead(UBL_RC_IMG_PG_BEG, UBL_MD_PG_OFFSET, (uint8 *)(crc + 1), 2);

		if(crc[1] != 0)
		{
			crc[1] ^= 0xFFFF; // Only write to zero bits that are not already zero.
			crc[0] = 0xFFFF;
			HalFlashWrite((UBL_MD_ADDR - 2) / HAL_FLASH_WORD_SIZE, (uint8 *)crc, 1);
		}

		Onboard_soft_reset();
	}

	return MT_RPC_ERR_COMMAND_ID;
}
#endif

void _itoa(uint16 num, uint8 *buf, uint8 radix)
{
	char c, i;
	uint8 *p, rst[5];

	p = rst;
	for(i = 0; i < 5; i++, p++)
	{
		c = num % radix;				 // Isolate a digit
		*p = c + ((c < 10) ? '0' : '7'); // Convert to Ascii
		num /= radix;
		if(!num)
			break;
	}

	for(c = 0; c <= i; c++)
		*buf++ = *p--; // Reverse character order

	*buf = '\0';
}