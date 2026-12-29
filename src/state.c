/* The state of a stage, in main memory: the rules change it, and the view reads it. */
#include "rules/rules.h"

thing_t shots[SHOTS];
thing_t men[MEN];
punch_t punch;
uint8_t gun;
uint8_t ammo[4];
const uint8_t *gun_table;
const uint8_t *weak;
uint8_t weak_count;
int8_t moved_x, moved_y;
uint8_t sound_wanted;
uint8_t score[4];
uint8_t stage_n, energy, shield, arrest, arrests, dying, boss, rise, late, early;
uint8_t spawn_flip, drop_wait, drop_n, shoot_turn;
int8_t man_way;
uint8_t gun_16[1];
uint8_t *spawns;
uint8_t spawn_count;
const uint8_t *bank0, *moves, *sprite_sizes, *drops, *gun_ammo;
uint8_t body_x, body_y;
play_t play;
const stage_t *stage;
const int8_t *jump_steps;
uint8_t *map;
uint8_t column, level;
uint8_t gate, bare;
uint8_t beam, event, blast, blast_shot, warm_told;
uint8_t bits, bits_before, gate_moves;
uint16_t warm;
uint16_t map_size;
const uint8_t *beam_tiles;
const uint8_t *switch_list_on, *switch_list_off;
place_t place;
hook_t *hooks, *mines;
uint8_t rail_off, rail_turn, hanging, swing, reel;
uint8_t *codes;
const uint8_t *crowd, *glow_cells;
uint8_t glow_turn, finale, weak_aim, weak_turn;
uint8_t boss_act, boss_choice[4], boss_ready, boss_rest, boss_push, boss_leap, boss_falls;
uint8_t boss_count, boss_gun, boss_aim, boss_out_left, boss_out_right;
int8_t boss_to, boss_from, boss_keep_to, boss_keep_from;

const uint8_t aim_code[4] = { 0x18, 0x20, 0x24, 0x20 };     /* the boss takes aim */
const int8_t aim_x[4] = { 0, -4, -8, -4 };
uint8_t lives = 3;
