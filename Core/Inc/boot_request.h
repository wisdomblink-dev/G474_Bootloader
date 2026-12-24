/*
 * boot_request.h
 *
 *  Created on: 2026. 12. 24.
 *      Author: user
 */

#ifndef INC_BOOT_REQUEST_H_
#define INC_BOOT_REQUEST_H_

#include "stm32g4xx_hal.h"
#include <stdbool.h>

#define BOOT_REQUEST_MAGIC  0xB00710ADUL

static inline bool BootRequest_Init(void)
{
    __HAL_RCC_PWR_CLK_ENABLE();
    __HAL_RCC_RTCAPB_CLK_ENABLE();

    HAL_PWR_EnableBkUpAccess();

    uint32_t start = HAL_GetTick();

    while ((PWR->CR1 & PWR_CR1_DBP) == 0U)
    {
        if (HAL_GetTick() - start >= 100U)
            goto fail;
    }

    uint32_t rtc_src = __HAL_RCC_GET_RTC_SOURCE();

    if ((rtc_src != RCC_RTCCLKSOURCE_NONE) &&
        (rtc_src != RCC_RTCCLKSOURCE_LSI))
    {
        goto fail;
    }

    __HAL_RCC_LSI_ENABLE();

    start = HAL_GetTick();

    while (__HAL_RCC_GET_FLAG(RCC_FLAG_LSIRDY) == RESET)
    {
        if (HAL_GetTick() - start >= 100U)
            goto fail;
    }

    if (rtc_src == RCC_RTCCLKSOURCE_NONE)
    {
        __HAL_RCC_RTC_CONFIG(RCC_RTCCLKSOURCE_LSI);
    }

    __HAL_RCC_RTC_ENABLE();

    return true;

fail:
    HAL_PWR_DisableBkUpAccess();
    return false;
}

static inline bool BootRequest_Set(void)
{
    if (!BootRequest_Init())
        return false;

    TAMP->BKP0R = BOOT_REQUEST_MAGIC;

    bool result = (TAMP->BKP0R == BOOT_REQUEST_MAGIC);

    HAL_PWR_DisableBkUpAccess();

    return result;
}

static inline bool BootRequest_Consume(bool *requested)
{
    if (!BootRequest_Init())
        return false;

    *requested = (TAMP->BKP0R == BOOT_REQUEST_MAGIC);

    if (*requested)
    {
        TAMP->BKP0R = 0U;
    }

    bool result = !(*requested) || (TAMP->BKP0R == 0U);

    HAL_PWR_DisableBkUpAccess();

    return result;
}

#endif /* INC_BOOT_REQUEST_H_ */
