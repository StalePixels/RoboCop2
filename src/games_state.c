/* The state of the puzzle and of the range, in main memory. */
#include "front/front.h"

puzzle_t puzzle;
range_t range;
const uint8_t *range_order, *range_sizes;
uint8_t shown[FIELD];
uint8_t found[8];
