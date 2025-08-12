/*
 * BL.c
 *
 *  Created on: Dec 3, 2024
 *      Author: ahmed
 */

#include <stdint.h>
#include <string.h>
#include "BL.h"
#include "main.h"
#include "BL_private.h"

extern CRC_HandleTypeDef hcrc;
extern UART_HandleTypeDef huart2;
extern UART_HandleTypeDef huart4;

/***************************************************************************************************
 * @brief Reads and processes bootloader commands from the UART interface.
 *
 * @details This function continuously reads command packets from the UART interface. It first reads
 *          the packet length, then the command itself, and delegates handling to the corresponding
 *          command handler function.
 *
 * @retval None
 ***************************************************************************************************/
void Bootloader_UartReadData(void)
{
	uint8_t local_u8CmdPacket [255] = {0};

	HAL_Delay(50); /*receive ال function في تدخل esp استني*/

	HAL_UART_Transmit(&huart4, (uint8_t*)"Hello from Bootloader \n\r", 24, HAL_MAX_DELAY);

	HAL_UART_Transmit(&huart2, (uint8_t*)"Hello from Bootloader \n\r", 24, HAL_MAX_DELAY);

	while(1)
	{
		/*clear the command packet at every iteration*/
		memset(local_u8CmdPacket,0,255);

		/*read the first byte which includes the "length to follow" field in command packet*/
		HAL_UART_Receive(&huart4, local_u8CmdPacket, 1, HAL_MAX_DELAY);

		/*read the rest of command packet the size has been received previous*/
		HAL_UART_Receive(&huart4, &local_u8CmdPacket[1], local_u8CmdPacket[0], HAL_MAX_DELAY);

		/*check for Bootloader command code*/
		switch(local_u8CmdPacket[1])
		{
		case BL_GET_VER:BL_voidHandleGetVegCmd(local_u8CmdPacket)                      	;  break;
		case BL_GET_HELP:BL_voidHandleGetHelpCmd(local_u8CmdPacket)                   	;  break;
		case BL_GET_CID:BL_voidHandleGetCIDCmd(local_u8CmdPacket)                      	;  break;
		case BL_FLASH_ERASE:BL_voidHandleFlashEraseCmd(local_u8CmdPacket)              	;  break;
		case BL_MEM_WRITE:BL_voidHandleMemWriteCmd(local_u8CmdPacket)                  	;  break;
		case BL_Jump_To_NewAppArea : JumpToNewAppArea() 								;  break;
		}
	}
}


/***************************************************************************************************
 * @brief Executes the Jump To UserApp BackUp.
 *
 * @details This function Jump To User App Backup in Sector 6 (0x08040000)
 ***************************************************************************************************/
void JumpToNewAppArea(void)
{
	uint32_t NewAppResetHandlerAddress;
	uint32_t local_MSPVal;

	/*pointer to function to hold reset handler address of backup Area*/
	void (*NewApp_ResetHandler)(void);

	/*access first location in sector6 that is the location hold main stack pointer value*/
	 local_MSPVal = *((volatile uint32_t *)FLASH_SECTOR_6_BASE_ADDRESS);

	/*config MSP*/
	__asm volatile("MSR MSP, %0"::"r"(local_MSPVal));

	/*access second location in sector6 that is the address of reset handler*/
	NewAppResetHandlerAddress = *((volatile uint32_t *)NewApp_RESET_HANDLER_ADDRESS);

	/*assign reset handler address*/
	NewApp_ResetHandler = (void*)NewAppResetHandlerAddress;

	/*execute reset handler of backup Area*/
	NewApp_ResetHandler();
}


/***************************************************************************************************
 * @brief Verifies the CRC of a received command packet.
 *
 * @details This function calculates the CRC of the received data and compares it with the host's CRC.
 *
 * @param[in] copy_pu8DataArr Pointer to the data array containing the command packet.
 * @param[in] u8Length Length of the data array.
 * @param[in] copy_u32HostCrc CRC value received from the host.
 *
 * @retval CRC_SUCCESS if CRC matches, otherwise CRC_FAIL.
 ***************************************************************************************************/
static uint8_t u8VerfiyCrc(uint8_t* copy_pu8DataArr, uint8_t copy_u8Length, uint8_t copy_u32HostCrc)
{
	uint8_t Local_u8Ierator , Local_u8CRCStatus;

	uint32_t Local_u32AccCRC, Local_u32Temp;

	for(Local_u8Ierator = 0 ;Local_u8Ierator < copy_u8Length ; Local_u8Ierator++)
	{
		Local_u32Temp = copy_pu8DataArr[Local_u8Ierator];
		Local_u32AccCRC = HAL_CRC_Accumulate(&hcrc, &Local_u32Temp, 1);/*CRC result*/
	}
	__HAL_CRC_DR_RESET(&hcrc);

	if(Local_u32AccCRC == copy_u32HostCrc)
	{
		Local_u8CRCStatus = CRC_SUCCESS;
	}
	else
	{
		Local_u8CRCStatus = CRC_FAIL;
	}

	return CRC_SUCCESS;
}

/***************************************************************************************************
 * @brief Sends an acknowledgment with a specific reply length.
 *
 * @details This function transmits an acknowledgment (ACK) followed by the reply length to the host.
 *
 * @param[in] copy_u8ReplyLength Length of the reply.
 *
 * @retval None
 ***************************************************************************************************/
static void voidSendAck(uint8_t copy_u8ReplyLenght)
{
	uint8_t Local_u8AckBuffer[2] = {BL_ACK,copy_u8ReplyLenght};

	HAL_UART_Transmit(&huart4, Local_u8AckBuffer, 2, HAL_MAX_DELAY);
}

/***************************************************************************************************
 * @brief Sends a negative acknowledgment (NACK) to the host.
 *
 * @details This function transmits a NACK signal to indicate an error or invalid command.
 *
 * @retval None
 ***************************************************************************************************/
static void viodSendNAck(void)
{
	uint8_t Local_u8NACK[2] = {BL_NACK, 0};

	HAL_UART_Transmit(&huart4, Local_u8NACK, 1, HAL_MAX_DELAY);
}

/***************************************************************************************************
 * @brief Handles the "Get Version" command.
 *
 * @details This function verifies the CRC of the received command packet and sends the bootloader
 *          version to the host if the CRC is valid.
 *
 * @param[in] copy_pu8CmdPacket Pointer to the command packet received from the host.
 *
 * @retval None
 ***************************************************************************************************/
void BL_voidHandleGetVegCmd(uint8_t * copy_pu8CmdPacket)
{
	uint8_t Local_u8BLVersion , Local_u8CRCStatus , Local_u8CmdLen;
	uint32_t Local_u32HostCRC;

	Local_u8CmdLen = copy_pu8CmdPacket[0] + 1;

	Local_u32HostCRC = *((uint32_t *) (copy_pu8CmdPacket + Local_u8CmdLen - 4));

	Local_u8CRCStatus = u8VerfiyCrc(copy_pu8CmdPacket,(Local_u8CmdLen - 4),Local_u32HostCRC);

	if(Local_u8CRCStatus == CRC_SUCCESS)
	{

		voidSendAck(1u); /*bootloader version has size of 1 byte*/

		Local_u8BLVersion = BL_VERSION;

		HAL_Delay(200); /*receive ال function في تدخل esp استني*/
		HAL_UART_Transmit(&huart4,&Local_u8BLVersion, 1, HAL_MAX_DELAY);
	}
	else
	{
		viodSendNAck();
	}

}

/***************************************************************************************************
 * @brief Handles the "Get Help" command.
 *
 * @details This function verifies the CRC of the received command packet and sends a list of
 *          supported bootloader commands to the host if the CRC is valid.
 *
 * @param[in] copy_pu8CmdPacket Pointer to the command packet received from the host.
 *
 * @retval None
 ***************************************************************************************************/
void BL_voidHandleGetHelpCmd(uint8_t * copy_pu8CmdPacket)
{
	uint8_t Local_u8CRCStatus , Local_u8CmdLen;
	uint32_t Local_u32HostCRC;

	Local_u8CmdLen = copy_pu8CmdPacket[0] + 1;

	Local_u32HostCRC = *((uint32_t *) (copy_pu8CmdPacket + Local_u8CmdLen - 4));

	Local_u8CRCStatus = u8VerfiyCrc(copy_pu8CmdPacket,(Local_u8CmdLen - 4),Local_u32HostCRC);

	if(Local_u8CRCStatus == CRC_SUCCESS)
	{
		uint8_t Local_pu8BLCommands [] = {

				BL_GET_VER              ,
				BL_GET_HELP             ,
				BL_GET_CID              ,
				BL_FLASH_ERASE          ,
				BL_MEM_WRITE            ,
				BL_Jump_To_NewAppArea

		};

		voidSendAck(sizeof(Local_pu8BLCommands)); /*Relpay size will the size of the command array*/

		HAL_Delay(200);
		HAL_UART_Transmit(&huart4, Local_pu8BLCommands, sizeof(Local_pu8BLCommands), HAL_MAX_DELAY);
	}
	else
	{
		viodSendNAck();
	}
}

/***************************************************************************************************
 * @brief Handles the "Get Chip ID" command.
 *
 * @details This function verifies the CRC of the received command packet and sends the chip ID to
 *          the host if the CRC is valid.
 *
 * @param[in] copy_pu8CmdPacket Pointer to the command packet received from the host.
 *
 * @retval None
 ***************************************************************************************************/
void BL_voidHandleGetCIDCmd(uint8_t * copy_pu8CmdPacket)
{
	uint8_t Local_u8CRCStatus , Local_u8CmdLen ;
	uint32_t Local_u32HostCRC;

	Local_u8CmdLen = copy_pu8CmdPacket[0] + 1;

	Local_u32HostCRC = *((uint32_t *) (copy_pu8CmdPacket + Local_u8CmdLen - 4));

	Local_u8CRCStatus = u8VerfiyCrc(copy_pu8CmdPacket,(Local_u8CmdLen - 4),Local_u32HostCRC);

	if(Local_u8CRCStatus == CRC_SUCCESS)
	{
		uint16_t Local_u8ChipID = DBGMCU_IDCODE_REG & 0x0fff;

		voidSendAck(2u); /*Chip ID  has size of 2 byte*/

		HAL_Delay(200);
		HAL_UART_Transmit(&huart4,(uint8_t*)&Local_u8ChipID, 2, HAL_MAX_DELAY);

	}
	else
	{
		viodSendNAck();
	}
}
/***************************************************************************************************
 * @brief Handles the "Get Read Protection Status" command.
 *
 * @details This function verifies the CRC of the received command packet and sends the read
 *          protection status to the host if the CRC is valid.
 *
 * @param[in] copy_pu8CmdPacket Pointer to the command packet received from the host.
 *
 * @retval None
 ***************************************************************************************************/
void BL_voidHandleRDPStatusCmd(uint8_t * copy_pu8CmdPacket)
{
	uint8_t Local_u8CRCStatus , Local_u8CmdLen;
	uint32_t Local_u32HostCRC;

	Local_u8CmdLen = copy_pu8CmdPacket[0] + 1;

	Local_u32HostCRC = *((uint32_t *) (copy_pu8CmdPacket + Local_u8CmdLen - 4));

	Local_u8CRCStatus = u8VerfiyCrc(copy_pu8CmdPacket,(Local_u8CmdLen - 4),Local_u32HostCRC);

	if(Local_u8CRCStatus == CRC_SUCCESS)
	{
		uint8_t Local_u8RDPSatuts = (uint8_t)((RDP_USER_OPTION_WORD >> 8) &0xFF);

		voidSendAck(1u); /*Read protection status has size of 1 byte*/

		HAL_UART_Transmit(&huart4, &Local_u8RDPSatuts, 1, HAL_MAX_DELAY);
	}
	else
	{
		viodSendNAck();
	}
}

/***************************************************************************************************
 * @brief Handles the "Go to Address" command.
 *
 * @details This function verifies the CRC of the received command packet and validates the address
 *          provided by the host. If valid, it jumps to the specified address.
 *
 * @param[in] copy_pu8CmdPacket Pointer to the command packet received from the host.
 *
 * @retval None
 ***************************************************************************************************/
void BL_voidHandleGoToAddressCmd(uint8_t * copy_pu8CmdPacket)
{
	uint8_t Local_u8CRCStatus , Local_u8CmdLen;
	uint32_t Local_u32HostCRC;

	Local_u8CmdLen = copy_pu8CmdPacket[0] + 1;

	Local_u32HostCRC = *((uint32_t *) (copy_pu8CmdPacket + Local_u8CmdLen - 4));

	Local_u8CRCStatus = u8VerfiyCrc(copy_pu8CmdPacket,(Local_u8CmdLen - 4),Local_u32HostCRC);

	if(Local_u8CRCStatus == CRC_SUCCESS)
	{
		uint8_t Local_u8AddressValidStatus;
		uint32_t Loacl_u32Address;

		voidSendAck(1u); /*reply is ADDRESS VALID or ADDRESS INVALID which have size of 1 byte*/

		/*get address sent by host*/
		Loacl_u32Address = *((uint32_t*)&copy_pu8CmdPacket[2]);

		/*check host address status*/
		Local_u8AddressValidStatus = u8ValidateAddress(Loacl_u32Address);

		if(Local_u8AddressValidStatus == ADDRESS_VALID)
		{
			HAL_UART_Transmit(&huart4, &Local_u8AddressValidStatus, 1, HAL_MAX_DELAY);

			/*define poiner to function*/
			void(*pvFuncPtr)(void) = NULL;

			Loacl_u32Address |= 1; /*set first bit to  make t-bit = 1*/

			pvFuncPtr = (void*) Loacl_u32Address;

			pvFuncPtr();
		}

		else
		{
			/*in this case Local_u8AddressValidStatus = ADDRESS INVALID*/
			HAL_UART_Transmit(&huart4, &Local_u8AddressValidStatus, 1, HAL_MAX_DELAY);
		}

	}
	else
	{
		viodSendNAck();
	}
}

/***************************************************************************************************
 * @brief Validates a memory address provided by the host.
 *
 * @details This function checks if the given address lies within valid flash or SRAM ranges.
 *
 * @param[in] copy_u32Address The memory address to validate.
 *
 * @retval ADDRESS_VALID if the address is valid, otherwise ADDRESS_INVALID.
 ***************************************************************************************************/
static uint8_t u8ValidateAddress(uint32_t copy_u32Address)
{
	uint8_t Local_AddressStatus = ADDRESS_VALID;

	if((copy_u32Address >= FLASH_BASE) && (copy_u32Address < FLASH_END))
	{
		Local_AddressStatus = ADDRESS_VALID;
	}

	else if((copy_u32Address >= SRAM1_BASE) && (copy_u32Address < (SRAM1_BASE+(128*1024))))
	{
		Local_AddressStatus = ADDRESS_VALID;
	}
	else
	{
		Local_AddressStatus = ADDRESS_INVALID;
	}
	return Local_AddressStatus;
}

/***************************************************************************************************
 * @brief Handles the "Flash Erase" command.
 *
 * @details This function verifies the CRC of the received command packet and erases the specified
 *          flash sectors if the CRC is valid.
 *
 * @param[in] copy_pu8CmdPacket Pointer to the command packet received from the host.
 *
 * @retval None
 ***************************************************************************************************/
void BL_voidHandleFlashEraseCmd(uint8_t * copy_pu8CmdPacket)
{
	uint8_t Local_u8CRCStatus , Local_u8CmdLen;
	uint32_t Local_u32HostCRC;

	Local_u8CmdLen = copy_pu8CmdPacket[0] + 1;

	Local_u32HostCRC = *((uint32_t *) (copy_pu8CmdPacket + Local_u8CmdLen - 4));

	Local_u8CRCStatus = u8VerfiyCrc(copy_pu8CmdPacket,(Local_u8CmdLen - 4),Local_u32HostCRC);

	if(Local_u8CRCStatus == CRC_SUCCESS)
	{
		uint8_t Local_EraseStatus;

		voidSendAck(1u); /*replay is Local_EraseStatus which has size of 1 byte*/

		/*Indicator for erasing operation*/
		HAL_GPIO_WritePin(LD2_GPIO_Port	, LD2_Pin, GPIO_PIN_SET);

		/*erase flash*/
		Local_EraseStatus = u8ExecuteFlashErase(copy_pu8CmdPacket[2], copy_pu8CmdPacket[3]);

		HAL_GPIO_WritePin(LD2_GPIO_Port	, LD2_Pin, GPIO_PIN_RESET);

		if(Local_EraseStatus == HAL_OK)
		{
			HAL_UART_Transmit(&huart2, (uint8_t*)"flash erased\n\r", 14, HAL_MAX_DELAY);
		}
		else
		{
			HAL_UART_Transmit(&huart2, (uint8_t*)"flash Erase Error\n\r", 19, HAL_MAX_DELAY);
		}

	}
	else
	{
		viodSendNAck();
	}
}

/***************************************************************************************************
 * @brief Executes the flash erase operation.
 *
 * @details This function performs a sector erase or mass erase based on the provided parameters.
 *
 * @param[in] copy_u8SectorNumber The starting sector number to erase.
 * @param[in] copy_u8NumberOfSector The number of sectors to erase.
 *
 * @retval HAL_OK if the erase operation is successful, otherwise HAL_ERROR.
 ***************************************************************************************************/
static uint8_t u8ExecuteFlashErase(uint8_t copy_u8SectorNumber, uint8_t copy_u8NumberOfSector)
{
	  HAL_StatusTypeDef Local_ErrorStatus = HAL_OK;

	  if((copy_u8NumberOfSector > 8) && (copy_u8SectorNumber != 0xFF))
	  {
		  Local_ErrorStatus = HAL_ERROR;
	  }

	  else if((copy_u8SectorNumber > 7) && (copy_u8NumberOfSector != 0xFF))
	  {
		  Local_ErrorStatus = HAL_ERROR;
	  }
	  else
	  {
		  FLASH_EraseInitTypeDef Local_MyErase;

		  uint32_t Local_u32SectorError;

		  if(copy_u8SectorNumber == 0xFF)
		  {
			  /*mass erase option is required*/
			  Local_MyErase.TypeErase = FLASH_TYPEERASE_MASSERASE;
		  }
		  else
		  {
			  /*sector is required*/
			  uint8_t Local_u8RemainingSectors = 8 - copy_u8SectorNumber;

			  if(copy_u8NumberOfSector > Local_u8RemainingSectors)
			  {
				  /*if number of sectors is bigger than max , make it equal maximum*/
				  copy_u8NumberOfSector = Local_u8RemainingSectors;
			  }
			  else
			  {
				  /*Do nothing*/
			  }

			  Local_MyErase.TypeErase = FLASH_TYPEERASE_SECTORS;
			  Local_MyErase.Sector = copy_u8SectorNumber;
			  Local_MyErase.NbSectors = copy_u8NumberOfSector;
		  }

		  Local_MyErase.VoltageRange = FLASH_VOLTAGE_RANGE_3;
		  Local_MyErase.Banks = FLASH_BANK_1;

		  /**unlock flash before erasing*/
		  HAL_FLASH_Unlock();
		  Local_ErrorStatus = HAL_FLASHEx_Erase(&Local_MyErase, &Local_u32SectorError);
		  /*lock flash agin*/
		  HAL_FLASH_Lock();
	  }
	  return Local_ErrorStatus;
}

/***************************************************************************************************
 * @brief Handles the "Memory Write" command.
 *
 * @details This function processes a memory write request from the host. It validates the CRC of the
 *          command packet and the provided memory address. If the address is valid, the function writes
 *          the payload to the specified address in either flash or SRAM memory and sends the status
 *          of the write operation back to the host. If the address or CRC is invalid, a NACK is sent.
 *
 * @param[in] copy_pu8CmdPacket Pointer to the command packet received from the host.
 *
 * @retval None
 ***************************************************************************************************/
void BL_voidHandleMemWriteCmd(uint8_t * copy_pu8CmdPacket)
{
	uint8_t Local_u8CRCStatus , Local_u8CmdLen;
	uint32_t Local_u32HostCRC;

	Local_u8CmdLen = copy_pu8CmdPacket[0] + 1;

	Local_u32HostCRC = *((uint32_t *) (copy_pu8CmdPacket + Local_u8CmdLen - 4));

	Local_u8CRCStatus = u8VerfiyCrc(copy_pu8CmdPacket,(Local_u8CmdLen - 4),Local_u32HostCRC);

	if(Local_u8CRCStatus == CRC_SUCCESS)
	{
		uint8_t Local_u8WritStatus;

		uint32_t Local_u32Address = *((volatile uint32_t *)&copy_pu8CmdPacket[2]);


		uint8_t Local_u8AddressStatus = u8ValidateAddress(Local_u32Address);

		voidSendAck(1u); /*Local_u8WritStatus has size of 1 byte*/

		if(Local_u8AddressStatus ==  ADDRESS_VALID)
		{
			uint8_t Local_u8PayLoadLength = copy_pu8CmdPacket[6];

			Local_u8WritStatus = u8ExecuteMemWrite(&copy_pu8CmdPacket[7], Local_u32Address, Local_u8PayLoadLength);
		}
		else
		{
			Local_u8WritStatus = WRITING_ERROR;
		}


		if(Local_u8WritStatus == HAL_OK)
		{
			HAL_UART_Transmit(&huart2, (uint8_t*)"Memory write has done\n\r", 23, HAL_MAX_DELAY);
		}
		else
		{
			HAL_UART_Transmit(&huart2, (uint8_t*)"Memory write Error\n\r", 20, HAL_MAX_DELAY);
		}
	}
	else
	{
		viodSendNAck();
	}
}

/***************************************************************************************************
 * @brief Executes the memory write operation.
 *
 * @details This function writes data from a buffer to a specified memory address. If the address is
 *          within the flash memory range, it unlocks the flash, writes the data, and locks it again.
 *          If the address is in SRAM, the function directly writes the data. The status of the
 *          operation is returned to indicate success or failure.
 *
 * @param[in] copy_pu8Buffer Pointer to the buffer containing data to write.
 * @param[in] copy_u32Address The memory address where the data will be written.
 * @param[in] copy_u8Length Length of the data to be written.
 *
 * @retval HAL_OK if the write operation is successful, otherwise HAL_ERROR.
 ***************************************************************************************************/
static uint8_t u8ExecuteMemWrite(uint8_t* copy_pu8Buffer , uint32_t copy_u32Address , uint8_t copy_u8Length)
{
	uint8_t Loacl_u8ErrorSatus = HAL_OK;

	if((copy_u32Address >= FLASH_BASE) && (copy_u32Address < FLASH_END))
	{
		uint8_t Local_u8Iterator;

		/*unlock flash*/
		HAL_FLASH_Unlock();

		for(Local_u8Iterator = 0 ; Local_u8Iterator < copy_u8Length ; Local_u8Iterator++)
		{
			Loacl_u8ErrorSatus = HAL_FLASH_Program(FLASH_TYPEPROGRAM_BYTE, copy_u32Address + Local_u8Iterator, copy_pu8Buffer[Local_u8Iterator]);
		}

		HAL_FLASH_Lock();
	}
	else
	{
		/*writing in Sram*/
		uint8_t Local_u8Iterator;

		uint8_t* Local_u8Dest = (uint8_t*)copy_u32Address;

		for(Local_u8Iterator = 0 ; Local_u8Iterator < copy_u8Length ; Local_u8Iterator++)
		{
			Local_u8Dest[Local_u8Iterator] = copy_pu8Buffer[Local_u8Iterator];
		}
	}


	return Loacl_u8ErrorSatus;
}


