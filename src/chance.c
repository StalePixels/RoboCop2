/* Random numbers for the rules. The original takes them from the R register. */
#include "rules/rules.h"

uint16_t chance_seed = 0xACE1;

uint8_t chance(uint8_t source)
{
    chance_seed ^= chance_seed << 7;
    chance_seed ^= chance_seed >> 9;
    chance_seed ^= chance_seed << 8;
    return (uint8_t)(chance_seed >> 8) + source;
}
