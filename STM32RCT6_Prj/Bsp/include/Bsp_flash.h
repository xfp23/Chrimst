#ifndef BSP_FLASH_H
#define BSP_FLASH_H

#include <stdint.h>
#include <stddef.h>
#include "stm32f1xx_hal.h"

#ifdef __cplusplus
extern "C"
{
#endif

/* ============================================================================
 *  芯片参数 (STM32F103RCT6: 256KB, 页 2KB, 半字编程)
 *  F103 小/中容量页为 1KB, 改 FLASH_PAGE_SIZE_BYTES 即可
 * ==========================================================================*/
#ifndef FLASH_BASE_ADDR
#define FLASH_BASE_ADDR         (0x08000000u)
#endif
#ifndef FLASH_TOTAL_SIZE
#define FLASH_TOTAL_SIZE        (256u * 1024u)
#endif
#ifndef FLASH_PAGE_SIZE_BYTES
#define FLASH_PAGE_SIZE_BYTES   (2u * 1024u)
#endif
#define FLASH_END_ADDR          (FLASH_BASE_ADDR + FLASH_TOTAL_SIZE)
#define FLASH_PAGE_COUNT        (FLASH_TOTAL_SIZE / FLASH_PAGE_SIZE_BYTES)

/* ============================================================================
 *  Bootloader 预留 (现在没有 boot, 默认 0; 以后有了改这里即可)
 * ==========================================================================*/
#ifndef BOOTLOADER_FLASH_SIZE
#define BOOTLOADER_FLASH_SIZE   (0u)
#endif
#define BOOTLOADER_FLASH_START  (FLASH_BASE_ADDR)
#define BOOTLOADER_FLASH_END    (BOOTLOADER_FLASH_START + BOOTLOADER_FLASH_SIZE)

/* ============================================================================
 *  模拟 Dflash
 *  DFLASH_BASE_LIT 必须是字面量(AC6 要把它转成字符串), 且页对齐。
 *  改了 DFLASH_SIZE 记得同步改 BASE (默认: Flash 末尾 2KB)
 *  DFLASH_USE_ARRAY = 1: 本固件定义数组占位 (at 地址)
 *                    = 0: 不定义数组, 只按地址访问
 *                         (区域由 boot 或另一个固件占位, 或在 IROM1 里把这段排除)
 * ==========================================================================*/
#ifndef DFLASH_USE_ARRAY
#define DFLASH_USE_ARRAY        (0)
#endif
#ifndef DFLASH_SIZE
#define DFLASH_SIZE             (2u * 1024u)
#endif
#ifndef DFLASH_BASE_LIT
#define DFLASH_BASE_LIT         0x0803F800
#endif
#define DFLASH_BASE             ((uint32_t)DFLASH_BASE_LIT)
#define DFLASH_END              (DFLASH_BASE + DFLASH_SIZE)
#define DFLASH_SECTOR_SIZE      (FLASH_PAGE_SIZE_BYTES)
#define DFLASH_SECTOR_CNT       (DFLASH_SIZE / DFLASH_SECTOR_SIZE)

/* ============================================================================
 *  APP 区 (Pflash 可写 / EraseApp 的范围). 默认: boot 之后到 Dflash 之前
 *  注意: 运行中的代码如果在这个区域, 不要写/擦自己
 * ==========================================================================*/
#ifndef APP_FLASH_START
#define APP_FLASH_START         (BOOTLOADER_FLASH_END)
#endif
#ifndef APP_FLASH_END
#define APP_FLASH_END           (DFLASH_BASE)
#endif

/* 兼容旧命名 */
#define PFLASH_BLOCK0_BASE      (FLASH_BASE_ADDR)
#define PFLASH_END              (FLASH_END_ADDR)

/** 初始化 */
extern void Bsp_Flash_Init(void);

/** 读 Dflash (按扇区, len <= DFLASH_SECTOR_SIZE), 0 成功 -1 失败 */
extern int Bsp_Flash_ReadDflash(uint8_t sector, uint8_t *buf, size_t len);

/** 写 Dflash (按扇区). 整页写回, 超出 len 的部分为 0xFF. 内容未变化则不擦写 */
extern int Bsp_Flash_WriteDflash(uint8_t sector, const uint8_t *data, size_t len);

/** 读 Flash (boot 之后的任意区域) */
extern int Bsp_Flash_ReadPflash(uint32_t addr, uint8_t *buf, size_t len);

/** 写 APP 区. 任意地址/长度/对齐, 无需预擦除 (内部 读页->改->擦->写) */
extern int Bsp_Flash_WritePflash(uint32_t addr, const uint8_t *data, size_t len);

/** 擦除 APP 区 (block 只能为 0) */
extern int Bsp_Flash_EraseBlock(uint8_t block);

/** 按地址擦除 (页对齐, len 向上取整到页, 范围 APP_FLASH_START ~ Flash 末尾) */
extern int Bsp_Flash_Erase(uint32_t addr, size_t len);

/** 擦除指定页 (sect: 相对 Flash 起始的页号, boot 区会被拒绝) */
extern int Bsp_Flash_EraseSect(uint8_t block, uint32_t sect);

/** 按绝对地址写 Dflash 区内任意位置, 无需预擦除 */
extern int Bsp_Flash_WriteDflash_Addr(uint32_t addr, const uint8_t *data, size_t len);

/** 擦除整个 APP 区 */
extern int Bsp_Flash_EraseApp(void);

#ifdef __cplusplus
}
#endif

#endif
