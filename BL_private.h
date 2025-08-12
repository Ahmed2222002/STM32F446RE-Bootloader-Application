/*
 * BL_private.h
 *
 *  Created on: Dec 3, 2024
 *      Author: ahmed
 */

#ifndef INC_BL_PRIVATE_H_
#define INC_BL_PRIVATE_H_


#define CRC_SUCCESS 		            0u
#define CRC_FAIL			            1u

#define BL_VERSION			            1u

#define DBGMCU_IDCODE_REG                *((volatile uint32_t*)0xE0042000) /*register that hold chip ID*/
#define RDP_USER_OPTION_WORD             *((volatile uint32_t*)0x1FFFC000) /*read protection user option word*/

#define ADDRESS_INVALID                 0u
#define ADDRESS_VALID		            1u

#define WRITING_SUCCESS                 0u
#define WRITING_ERROR		            1u

#define FLASH_SECTOR_6_BASE_ADDRESS			0x08040000U
#define NewApp_RESET_HANDLER_ADDRESS		0x08040004U



static uint8_t u8VerfiyCrc(uint8_t* copy_pu8DataArr, uint8_t u8Length, uint8_t copy_u32HostCrc);
static void voidSendAck(uint8_t copy_u8ReplyLenght);
static void viodSendNAck(void);
static uint8_t u8ValidateAddress(uint32_t copy_u32Address);
static uint8_t u8ExecuteFlashErase(uint8_t copy_u8SectorNumber, uint8_t copy_u8NumberOfSector);
static uint8_t u8ExecuteMemWrite(uint8_t* copy_pu8Buffer , uint32_t copy_u32Address , uint8_t copy_u8Length);


#endif /* INC_BL_PRIVATE_H_ */
