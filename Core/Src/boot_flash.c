/*
 * boot_flash.c
 *
 *  Created on: 2026. 12. 24.
 *      Author: user
 */


#include "boot_flash.h"

#include <stdbool.h>

uint32_t BootFlash_GetPageSize(void)
{
    if ((FLASH->OPTR & FLASH_OPTR_DBANK) != 0U)
    {
        return 2048U;
    }

    return 4096U;
}

static bool BootFlash_IsNormalMapping(void)
{
    __HAL_RCC_SYSCFG_CLK_ENABLE();

    return (SYSCFG->MEMRMP & SYSCFG_MEMRMP_FB_MODE) == 0U;
}

HAL_StatusTypeDef BootFlash_ErasePage(uint32_t address)
{
    FLASH_EraseInitTypeDef erase = {0};
    uint32_t pageError;
    uint32_t pageSize = BootFlash_GetPageSize();

    /* Address protection */
    if ((address < BL_FLASH_APP_START) ||
        (address > BL_FLASH_END - pageSize) ||
        ((address % pageSize) != 0U) ||
        !BootFlash_IsNormalMapping())
    {
        return HAL_ERROR;
    }

    erase.TypeErase = FLASH_TYPEERASE_PAGES;
    erase.NbPages = 1;

    /* Bank and page calculation */
    if (((FLASH->OPTR & FLASH_OPTR_DBANK) != 0U) &&
        (address >= 0x08040000UL))
    {
        erase.Banks = FLASH_BANK_2;
        erase.Page = (address - 0x08040000UL) / pageSize;
    }
    else
    {
        erase.Banks = FLASH_BANK_1;
        erase.Page = (address - 0x08000000UL) / pageSize;
    }

    if (HAL_FLASH_Unlock() != HAL_OK)
        return HAL_ERROR;

    __HAL_FLASH_CLEAR_FLAG(FLASH_FLAG_OPTVERR);

    HAL_StatusTypeDef result =
        HAL_FLASHEx_Erase(&erase, &pageError);

    HAL_FLASH_Lock();

    return result;
}

HAL_StatusTypeDef BootFlash_Program64(uint32_t address,
                                     uint64_t data)
{
    if ((address < BL_FLASH_APP_START) ||
        (address > BL_FLASH_END - 8U) ||
        ((address & 0x7U) != 0U) ||
        !BootFlash_IsNormalMapping())
    {
        return HAL_ERROR;
    }

    /* Verify erased state */
    if (*(volatile uint64_t *)address != UINT64_MAX)
        return HAL_ERROR;

    if (data == UINT64_MAX)
        return HAL_OK;

    if (HAL_FLASH_Unlock() != HAL_OK)
        return HAL_ERROR;

    HAL_StatusTypeDef result =
        HAL_FLASH_Program(FLASH_TYPEPROGRAM_DOUBLEWORD,
                          address, data);

    HAL_FLASH_Lock();

    return result;
}
