#include "Bsp_flash.h"
#include "main.h"
#include <string.h>

/* ============================================================================
 *  编译期检查
 * ==========================================================================*/
#define BSP_SA(cond, name)  typedef char bsp_sa_##name[(cond) ? 1 : -1]

BSP_SA((FLASH_PAGE_SIZE_BYTES & (FLASH_PAGE_SIZE_BYTES - 1u)) == 0u, page_pow2);
BSP_SA((DFLASH_BASE % FLASH_PAGE_SIZE_BYTES) == 0u,                  dflash_base_align);
BSP_SA((DFLASH_SIZE % FLASH_PAGE_SIZE_BYTES) == 0u && DFLASH_SIZE,   dflash_size_align);
BSP_SA(DFLASH_END <= FLASH_END_ADDR,                                 dflash_in_flash);
BSP_SA((APP_FLASH_START % FLASH_PAGE_SIZE_BYTES) == 0u,              app_start_align);

/* ============================================================================
 *  Dflash 占位数组
 *  注意: 不要通过数组名读数据 (const 可能被编译器折叠), 一律走地址 + volatile
 * ==========================================================================*/
#define BSP_STR(x)   #x
#define BSP_XSTR(x)  BSP_STR(x)

#if DFLASH_USE_ARRAY
  #if defined(__CC_ARM)                           /* Keil AC5 */
    const uint8_t g_DflashArea[DFLASH_SIZE]
        __attribute__((at(DFLASH_BASE_LIT), used)) = { 0xFFu };
  #elif defined(__ARMCC_VERSION)                  /* Keil AC6 */
    const uint8_t g_DflashArea[DFLASH_SIZE]
        __attribute__((section(".ARM.__at_" BSP_XSTR(DFLASH_BASE_LIT)), used)) = { 0xFFu };
  #else                                           /* GCC: 需在 ld 中定义 .dflash 段 */
    const uint8_t g_DflashArea[DFLASH_SIZE]
        __attribute__((section(".dflash"), used)) = { 0xFFu };
  #endif
  #define DFLASH_ADDR   ((uint32_t)(uintptr_t)g_DflashArea)   /* 保留链接引用 */
#else
  #define DFLASH_ADDR   (DFLASH_BASE)
#endif

/* ============================================================================
 *  页缓冲 (RAM)
 * ==========================================================================*/
static uint8_t s_PageBuf[FLASH_PAGE_SIZE_BYTES] __attribute__((aligned(4)));

/* ============================================================================
 *  工具
 * ==========================================================================*/
static int prv_InRange(uint32_t addr, size_t len, uint32_t start, uint32_t end)
{
    if (addr < start || addr >= end) return 0;
    if (len > (size_t)(end - addr))  return 0;
    return 1;
}

/* 用 volatile 读 Flash, 防止编译器按 const 数组折叠 */
static void prv_Read(uint8_t *dst, uint32_t addr, size_t len)
{
    const volatile uint8_t *p = (const volatile uint8_t *)addr;
    while (len--) *dst++ = *p++;
}

static int prv_Differ(uint32_t addr, const uint8_t *buf, size_t len)
{
    const volatile uint8_t *p = (const volatile uint8_t *)addr;
    for (size_t i = 0; i < len; i++)
    {
        if (p[i] != buf[i]) return 1;
    }
    return 0;
}

/* ============================================================================
 *  端口层 (换芯片只改这一段)
 *  STM32F1: 页擦除 + 半字编程
 *  F4/H7:   擦除单位是 16K~128K 扇区, 编程单位是字/256bit,
 *           页缓冲方案放不下大扇区, 需另做 (见说明)
 * ==========================================================================*/
static int port_ErasePage(uint32_t pageAddr)
{
    FLASH_EraseInitTypeDef ei;
    uint32_t page_err = 0xFFFFFFFFu;

    ei.TypeErase   = FLASH_TYPEERASE_PAGES;
    ei.Banks       = FLASH_BANK_1;
    ei.PageAddress = pageAddr;
    ei.NbPages     = 1u;

    if (HAL_FLASHEx_Erase(&ei, &page_err) != HAL_OK) return -1;
    if (page_err != 0xFFFFFFFFu) return -1;
    return 0;
}

static int port_ProgramUnit(uint32_t addr, const uint8_t *src)
{
    uint16_t hw = (uint16_t)(src[0] | ((uint16_t)src[1] << 8));
    if (hw == 0xFFFFu) return 0;                 /* 擦除态无需编程 */
    return (HAL_FLASH_Program(FLASH_TYPEPROGRAM_HALFWORD, addr, hw) == HAL_OK) ? 0 : -1;
}
#define PORT_PROGRAM_UNIT   (2u)

static void port_Begin(void)
{
    HAL_FLASH_Unlock();
    __HAL_FLASH_CLEAR_FLAG(FLASH_FLAG_EOP | FLASH_FLAG_PGERR | FLASH_FLAG_WRPERR);
}
static void port_End(void)
{
    HAL_FLASH_Lock();
}

/* ============================================================================
 *  内部: 擦页 / 整页写回 / 读改写
 * ==========================================================================*/
/* 擦连续若干页 (addr 页对齐, 调用者已检查范围) */
static int prv_ErasePages(uint32_t addr, uint32_t pages)
{
    uint32_t i, w;
    int ret = 0;

    port_Begin();
    for (i = 0; i < pages; i++)
    {
        if (port_ErasePage(addr + i * FLASH_PAGE_SIZE_BYTES) != 0) { ret = -1; break; }
    }
    port_End();
    if (ret != 0) return -1;

    /* 校验全 0xFF */
    const volatile uint32_t *p = (const volatile uint32_t *)addr;
    uint32_t words = (pages * FLASH_PAGE_SIZE_BYTES) / 4u;
    for (w = 0; w < words; w++)
    {
        if (p[w] != 0xFFFFFFFFu) return -1;
    }
    return 0;
}

/* 把 s_PageBuf 整页写到 base (内容相同则跳过) */
static int prv_CommitPage(uint32_t base)
{
    uint32_t i;
    int ret = 0;

    if (!prv_Differ(base, s_PageBuf, FLASH_PAGE_SIZE_BYTES)) return 0;

    if (prv_ErasePages(base, 1u) != 0) return -1;

    port_Begin();
    for (i = 0; i < FLASH_PAGE_SIZE_BYTES; i += PORT_PROGRAM_UNIT)
    {
        if (port_ProgramUnit(base + i, &s_PageBuf[i]) != 0) { ret = -1; break; }
    }
    port_End();
    if (ret != 0) return -1;

    return prv_Differ(base, s_PageBuf, FLASH_PAGE_SIZE_BYTES) ? -1 : 0;
}

/* 读改写: 任意地址/长度, 无需预擦除 (调用者已检查范围) */
static int prv_WriteRmw(uint32_t addr, const uint8_t *data, size_t len)
{
    while (len > 0u)
    {
        uint32_t base = addr & ~(FLASH_PAGE_SIZE_BYTES - 1u);
        uint32_t off  = addr - base;
        size_t   n    = FLASH_PAGE_SIZE_BYTES - off;
        if (n > len) n = len;

        prv_Read(s_PageBuf, base, FLASH_PAGE_SIZE_BYTES);   /* 1. 读整页到 RAM  */
        memcpy(&s_PageBuf[off], data, n);                   /* 2. 覆盖要写的部分 */
        if (prv_CommitPage(base) != 0) return -1;           /* 3. 擦页 + 整页写回 */

        addr += (uint32_t)n;
        data += n;
        len  -= n;
    }
    return 0;
}

/* ============================================================================
 *  API
 * ==========================================================================*/
void Bsp_Flash_Init(void)
{
    HAL_FLASH_Lock();
    __HAL_FLASH_CLEAR_FLAG(FLASH_FLAG_EOP | FLASH_FLAG_PGERR | FLASH_FLAG_WRPERR);
}

int Bsp_Flash_ReadDflash(uint8_t sector, uint8_t *buf, size_t len)
{
    if (buf == NULL || sector >= DFLASH_SECTOR_CNT || len > DFLASH_SECTOR_SIZE) return -1;

    prv_Read(buf, DFLASH_ADDR + (uint32_t)sector * DFLASH_SECTOR_SIZE, len);
    return 0;
}

int Bsp_Flash_WriteDflash(uint8_t sector, const uint8_t *data, size_t len)
{
    uint32_t base;

    if (data == NULL || sector >= DFLASH_SECTOR_CNT || len > DFLASH_SECTOR_SIZE) return -1;

    base = DFLASH_ADDR + (uint32_t)sector * DFLASH_SECTOR_SIZE;

    memset(s_PageBuf, 0xFF, sizeof(s_PageBuf));     /* 剩余部分保持 0xFF */
    memcpy(s_PageBuf, data, len);
    return prv_CommitPage(base);
}

int Bsp_Flash_WriteDflash_Addr(uint32_t addr, const uint8_t *data, size_t len)
{
    if (data == NULL) return -1;
    if (!prv_InRange(addr, len, DFLASH_ADDR, DFLASH_ADDR + DFLASH_SIZE)) return -1;

    return prv_WriteRmw(addr, data, len);
}

int Bsp_Flash_ReadPflash(uint32_t addr, uint8_t *buf, size_t len)
{
    if (buf == NULL) return -1;
    if (!prv_InRange(addr, len, BOOTLOADER_FLASH_END, FLASH_END_ADDR)) return -1;

    prv_Read(buf, addr, len);
    return 0;
}

int Bsp_Flash_WritePflash(uint32_t addr, const uint8_t *data, size_t len)
{
    if (data == NULL) return -1;
    if (!prv_InRange(addr, len, APP_FLASH_START, APP_FLASH_END)) return -1;

    return prv_WriteRmw(addr, data, len);
}

int Bsp_Flash_EraseApp(void)
{
    return prv_ErasePages(APP_FLASH_START,
                          (APP_FLASH_END - APP_FLASH_START) / FLASH_PAGE_SIZE_BYTES);
}

int Bsp_Flash_EraseBlock(uint8_t block)
{
    if (block != 0u) return -1;
    return Bsp_Flash_EraseApp();
}

int Bsp_Flash_Erase(uint32_t addr, size_t len)
{
    uint32_t pages;

    if (len == 0u) return 0;
    if (addr % FLASH_PAGE_SIZE_BYTES) return -1;
    if (!prv_InRange(addr, len, APP_FLASH_START, FLASH_END_ADDR)) return -1;  /* 禁止擦 boot */

    pages = (uint32_t)((len + FLASH_PAGE_SIZE_BYTES - 1u) / FLASH_PAGE_SIZE_BYTES);
    if (addr + pages * FLASH_PAGE_SIZE_BYTES > FLASH_END_ADDR) return -1;

    return prv_ErasePages(addr, pages);
}

int Bsp_Flash_EraseSect(uint8_t block, uint32_t sect)
{
    uint32_t addr;

    if (block != 0u || sect >= FLASH_PAGE_COUNT) return -1;

    addr = FLASH_BASE_ADDR + sect * FLASH_PAGE_SIZE_BYTES;
    if (addr < APP_FLASH_START) return -1;        /* 禁止擦 boot */

    return prv_ErasePages(addr, 1u);
}

