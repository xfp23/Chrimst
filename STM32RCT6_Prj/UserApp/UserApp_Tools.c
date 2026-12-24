#include "UserApp.h"

typedef struct
{
    uint16_t voltage;
    uint8_t percent;
} BatteryPoint_t;

static const BatteryPoint_t battery_table[] =
{
    {4200, 100},
    {4150,  95},
    {4110,  90},
    {4080,  85},
    {4020,  80},
    {3980,  75},
    {3950,  70},
    {3910,  65},
    {3870,  60},
    {3850,  55},
    {3840,  50},
    {3820,  45},
    {3800,  40},
    {3790,  35},
    {3770,  30},
    {3750,  25},
    {3730,  20},
    {3700,  15},
    {3650,  10},
    {3550,   5},
    {3300,   0},
};

#define BATTERY_TABLE_SIZE \
    (sizeof(battery_table) / sizeof(battery_table[0]))

uint8_t Battery_GetPercent(uint16_t voltage_mv)
{
    if (voltage_mv >= battery_table[0].voltage)
        return 100;

    if (voltage_mv <= battery_table[BATTERY_TABLE_SIZE - 1].voltage)
        return 0;

    for (uint8_t i = 0; i < BATTERY_TABLE_SIZE - 1; i++)
    {
        uint16_t v1 = battery_table[i].voltage;
        uint16_t v2 = battery_table[i + 1].voltage;

        if (voltage_mv <= v1 && voltage_mv >= v2)
        {
            uint8_t p1 = battery_table[i].percent;
            uint8_t p2 = battery_table[i + 1].percent;

            return p2 + (uint16_t)(voltage_mv - v2)
                       * (p1 - p2) / (v1 - v2);
        }
    }

    return 0;
}