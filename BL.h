/*
 * BL.h
 *
 *  Created on: Dec 3, 2024
 *      Author: ahmed
 */

#ifndef INC_BL_H_
#define INC_BL_H_

#define BL_ACK						0x41
#define BL_NACK						0x4E

#define BL_GET_VER                  0x51
#define BL_GET_HELP                 0x52
#define BL_GET_CID                  0x53
#define BL_FLASH_ERASE              0x54
#define BL_MEM_WRITE                0x55
#define BL_Jump_To_NewAppArea 		0x56

void Bootloader_UartReadData(void);
void JumpToNewAppArea(void);
void BL_voidHandleGetVegCmd(uint8_t * copy_pu8CmdPacket);
void BL_voidHandleGetHelpCmd(uint8_t * copy_pu8CmdPacket);
void BL_voidHandleGetCIDCmd(uint8_t * copy_pu8CmdPacket);
void BL_voidHandleGoToAddressCmd(uint8_t * copy_pu8CmdPacket);
void BL_voidHandleFlashEraseCmd(uint8_t * copy_pu8CmdPacket);
void BL_voidHandleMemWriteCmd(uint8_t * copy_pu8CmdPacket);



#endif /* INC_BL_H_ */
