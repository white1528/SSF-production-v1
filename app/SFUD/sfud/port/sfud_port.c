/*
 * This file is part of the Serial Flash Universal Driver Library.
 *
 * Copyright (c) 2016-2018, Armink, <armink.ztl@gmail.com>
 *
 * Permission is hereby granted, free of charge, to any person obtaining
 * a copy of this software and associated documentation files (the
 * 'Software'), to deal in the Software without restriction, including
 * without limitation the rights to use, copy, modify, merge, publish,
 * distribute, sublicense, and/or sell copies of the Software, and to
 * permit persons to whom the Software is furnished to do so, subject to
 * the following conditions:
 *
 * The above copyright notice and this permission notice shall be
 * included in all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED 'AS IS', WITHOUT WARRANTY OF ANY KIND,
 * EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF
 * MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.
 * IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY
 * CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT,
 * TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE
 * SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
 *
 * Function: Portable interface for each platform.
 * Created on: 2016-04-23
 */
#include <sfud.h>
#include <stdarg.h>
#include "main.h"
#include "cmsis_os.h"
/* SPI4 CS Control Macros */
#define SFUD_CS_GPIO_PORT   GPIOB
#define SFUD_CS_GPIO_PIN    GPIO_PIN_12
#define SFUD_CS_LOW()             HAL_GPIO_WritePin(SFUD_CS_GPIO_PORT, SFUD_CS_GPIO_PIN, GPIO_PIN_RESET)
#define SFUD_CS_HIGH()            HAL_GPIO_WritePin(SFUD_CS_GPIO_PORT, SFUD_CS_GPIO_PIN, GPIO_PIN_SET)
#define SFUD_SPI_HANDLE           (&hspi2)
#define SFUD_SPI_TIMEOUT_MS       1000
//#define SFUD_USE_ELOG

#ifdef SFUD_USE_ELOG
#include <elog.h>
#endif

static char log_buf[256];

/* SFUD SPI mutex handle */
static SemaphoreHandle_t sfud_mutex_handle = NULL;

void sfud_log_debug(const char *file, const long line, const char *format, ...);

static void spi_lock(const sfud_spi *spi)
{
    (void)spi;
    /* 仅在 RTOS 调度器运行后加锁，避免调度器启动前误调用 RTOS API */
    if (sfud_mutex_handle != NULL && xTaskGetSchedulerState() == taskSCHEDULER_RUNNING)
    {
        xSemaphoreTake(sfud_mutex_handle, portMAX_DELAY);
    }
}

static void spi_unlock(const sfud_spi *spi)
{
    (void)spi;
    if (sfud_mutex_handle != NULL && xTaskGetSchedulerState() == taskSCHEDULER_RUNNING)
    {
        xSemaphoreGive(sfud_mutex_handle);
    }
}

/* SPI4 CS control functions */
static void sfud_cs_select(void)
{
    SFUD_CS_LOW();
}

static void sfud_cs_deselect(void)
{
    SFUD_CS_HIGH();
}

/* 约 1 毫秒延时：调度器启动前采用忙等，启动后交出 CPU */
static void retry_delay_1ms(void)
{
    if (xTaskGetSchedulerState() == taskSCHEDULER_RUNNING)
    {
        vTaskDelay(pdMS_TO_TICKS(1));
    }
    else
    {
        for (volatile uint32_t i = 0; i < 12000U; i++)
        {
            __NOP();
        }
    }
}
/**
 * SPI write data then read data
 */
static sfud_err spi_write_read(const sfud_spi *spi, const uint8_t *write_buf, size_t write_size, uint8_t *read_buf,
                               size_t read_size)
{
    sfud_err result = SFUD_SUCCESS;
    HAL_StatusTypeDef hal_status;

    /**
     * add your spi write and read code
     */
    if (write_size)
    {
        SFUD_ASSERT(write_buf);
    }

    if (read_size)
    {
        SFUD_ASSERT(read_buf);
    }

    /* Select SPI device */
    sfud_cs_select();

    if (read_size > 0)
    {
        hal_status = HAL_SPI_Transmit(SFUD_SPI_HANDLE,
                                      (uint8_t *)write_buf, write_size, SFUD_SPI_TIMEOUT_MS);

        if (hal_status != HAL_OK)
        {
            result = SFUD_ERR_TIMEOUT;
        }
        hal_status = HAL_SPI_Receive(SFUD_SPI_HANDLE, (uint8_t*)read_buf, read_size, SFUD_SPI_TIMEOUT_MS);

        if(hal_status != HAL_OK)
        {
            result = SFUD_ERR_TIMEOUT;
        }

    }
    else
    {
        /* Write-only operation */
        hal_status = HAL_SPI_Transmit(SFUD_SPI_HANDLE,
                                      (uint8_t *)write_buf, write_size, SFUD_SPI_TIMEOUT_MS);

        if (hal_status != HAL_OK)
        {
            result = SFUD_ERR_TIMEOUT;
        }
    }

    /* Deselect SPI device */
    sfud_cs_deselect();

    return result;
}

#ifdef SFUD_USING_QSPI
/**
 * read flash data by QSPI
 */
static sfud_err qspi_read(const struct __sfud_spi *spi, uint32_t addr, sfud_qspi_read_cmd_format *qspi_read_cmd_format,
                          uint8_t *read_buf, size_t read_size)
{
    sfud_err result = SFUD_SUCCESS;

    /**
     * add your qspi read flash data code
     */

    return result;
}
#endif /* SFUD_USING_QSPI */




sfud_err sfud_spi_port_init(sfud_flash *flash)
{
    sfud_err result = SFUD_SUCCESS;

    /* Create SFUD SPI mutex for thread safety */
    if (sfud_mutex_handle == NULL)
    {
        sfud_mutex_handle = xSemaphoreCreateMutex();

        if (sfud_mutex_handle == NULL)
        {
            return SFUD_ERR_TIMEOUT;  /* Return timeout error if mutex creation fails */
        }
    }

    /**
     * add your port spi bus and device object initialize code like this:
     * 1. rcc initialize
     * 2. gpio initialize
     * 3. spi device initialize
     * 4. flash->spi and flash->retry item initialize
     *    flash->spi.wr = spi_write_read; //Required
     *    flash->spi.qspi_read = qspi_read; //Required when QSPI mode enable
     *    flash->spi.lock = spi_lock;
     *    flash->spi.unlock = spi_unlock;
     *    flash->spi.user_data = &spix;
     *    flash->retry.delay = null;
     *    flash->retry.times = 10000; //Required
     */

    switch (flash->index)
    {
        case SFUD_W25_DEVICE_INDEX:
        {
            flash->spi.wr = spi_write_read;
            flash->spi.lock = spi_lock;
            flash->spi.unlock = spi_unlock;
            /* about 1 millisecond delay */
            flash->retry.delay = retry_delay_1ms;
            /* adout 60 seconds timeout */
            flash->retry.times = 60 * 1000;
            break;
        }
    }

    return result;
}

/**
 * This function is print debug info.
 *
 * @param file the file which has call this function
 * @param line the line number which has call this function
 * @param format output format
 * @param ... args
 */
void sfud_log_debug(const char *file, const long line, const char *format, ...)
{
    va_list args;

    /* args point to the first variable parameter */
    va_start(args, format);
    #ifdef SFUD_USE_ELOG
    elog_raw("[SFUD](%s:%ld) ", file, line);
    #else
    printf("[SFUD](%s:%ld) ", file, line);
    #endif
    /* must use vprintf to print */
    vsnprintf(log_buf, sizeof(log_buf), format, args);
    #ifdef SFUD_USE_ELOG
    elog_raw("%s\n", log_buf);
    #else
    printf("%s\n", log_buf);
    #endif
    va_end(args);
}

/**
 * This function is print routine info.
 *
 * @param format output format
 * @param ... args
 */
void sfud_log_info(const char *format, ...)
{
    va_list args;

    /* args point to the first variable parameter */
    va_start(args, format);
    #ifdef SFUD_USE_ELOG
    elog_raw("[SFUD]");
    #else
    printf("[SFUD]");
    #endif
    /* must use vprintf to print */
    vsnprintf(log_buf, sizeof(log_buf), format, args);
    #ifdef SFUD_USE_ELOG
    elog_raw("%s\n", log_buf);
    #else
    printf("%s\n", log_buf);
    #endif
    va_end(args);
}
