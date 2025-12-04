#include "ch32x035_usb.h"
#include "ch32x035_conf.h"
#include "flash_fat16.h"
#include "debug.h"

extern void msc_ram_init();

volatile uint8_t g_app_download_finished = 0;
volatile uint8_t g_app_verify_state = 0;

volatile uint8_t *g_app_compile_time = NULL;
volatile uint8_t *g_app_version_str = NULL;
volatile uint32_t g_app_crc32 = 0;
volatile uint32_t *g_app_length = NULL;

static inline uint32_t crc32 (uint32_t crc, uint8_t *buf, uint32_t len) {
    crc ^= 0xffffffff;
    while (len--) {
        crc ^= *buf++;
        for (uint8_t i = 0; i < 8; ++i) {
            if (crc & 1)
                crc = (crc >> 1) ^ 0xEDB88320;
            else
                crc = (crc >> 1);
        }
    }
    return ~crc;
}

static inline void get_app_info (void) {
    g_app_compile_time = (uint8_t *)(VFAT16_FLASH_START_ADDR + 0);
    g_app_version_str = (uint8_t *)(VFAT16_FLASH_START_ADDR + 20);
    g_app_length = (uint32_t *)(VFAT16_FLASH_START_ADDR + 60);
}

static inline void app_check (void) {
    if (*g_app_length > VFAT16_FLASH_SIZE - 64) {
        return;
    }
    g_app_crc32 = crc32 (0x0D000721, (uint8_t *)(VFAT16_FLASH_START_ADDR + 64), (*g_app_length));

    if (g_app_crc32 == *(uint32_t*)(VFAT16_FLASH_START_ADDR + 64 + *g_app_length)) {
        g_app_verify_state = 1;
    }
}

static inline void io_init (void) {
    RCC_APB2PeriphClockCmd (RCC_APB2Periph_GPIOA | RCC_APB2Periph_GPIOB, ENABLE);
    GPIO_InitTypeDef GPIO_InitStruct;
    GPIO_InitStruct.GPIO_Pin = GPIO_Pin_3;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init (GPIOA, &GPIO_InitStruct);

    GPIO_InitStruct.GPIO_Pin = GPIO_Pin_7;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init (GPIOA, &GPIO_InitStruct);

    GPIO_InitStruct.GPIO_Pin = GPIO_Pin_12;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init (GPIOB, &GPIO_InitStruct);
}

int main (void) {
    NVIC_PriorityGroupConfig (NVIC_PriorityGroup_1);
    SystemCoreClockUpdate();
    Delay_Init();
    io_init();
    get_app_info();
    app_check();

    // enter DFU mode or check fail
    if (GPIO_ReadInputDataBit (GPIOA, GPIO_Pin_3) == 0 || g_app_verify_state == 0) {
        fat16_file_init();
        msc_ram_init();
    } else {
        GPIO_DeInit (GPIOA);
        GPIO_DeInit (GPIOB);
        GPIO_AFIODeInit();
        RCC_APB2PeriphClockCmd (RCC_APB2Periph_GPIOA | RCC_APB2Periph_GPIOB | RCC_APB2Periph_AFIO, DISABLE);
        NVIC_EnableIRQ (Software_IRQn);
        NVIC_SetPendingIRQ (Software_IRQn);
    }

    while (1) {
        GPIO_SetBits (GPIOA, GPIO_Pin_7);
        GPIO_ResetBits (GPIOB, GPIO_Pin_12);
        Delay_Ms (100);
        GPIO_ResetBits (GPIOA, GPIO_Pin_7);
        GPIO_SetBits (GPIOB, GPIO_Pin_12);
        Delay_Ms (100);


        if (g_app_download_finished) {
            g_app_download_finished = 0;
            Delay_Ms (1000);
            NVIC_SystemReset();
        }
    }
}

void SW_Handler (void) __attribute__ ((interrupt ("WCH-Interrupt-fast")));

void SW_Handler (void) {
    __asm ("li  a6, 0x3840");
    __asm ("jr  a6");
}
