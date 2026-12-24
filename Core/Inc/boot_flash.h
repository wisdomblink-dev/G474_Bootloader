/*
 * boot_flash.h
 *
 *  Created on: 2026. 12. 24.
 *      Author: user
 */

#ifndef INC_BOOT_FLASH_H_
#define INC_BOOT_FLASH_H_

#include "stm32g4xx_hal.h"

#define BL_FLASH_APP_START   0x08010000UL
#define BL_FLASH_META_START  0x0807F000UL
#define BL_FLASH_END         0x08080000UL

uint32_t BootFlash_GetPageSize(void);

HAL_StatusTypeDef BootFlash_ErasePage(uint32_t address);

HAL_StatusTypeDef BootFlash_Program64(uint32_t address,
                                     uint64_t data);

#endif /* INC_BOOT_FLASH_H_ */
