/* One pass of a platform stage. */
#include "../game.h"
#include "rules.h"

/* Left is right and up is down. */
static uint8_t swap_keys(uint8_t keys)
{
    uint8_t k = keys & K_FIRE;

    if (keys & K_LEFT)
        k |= K_RIGHT;
    if (keys & K_RIGHT)
        k |= K_LEFT;
    if (keys & K_UP)
        k |= K_DOWN;
    if (keys & K_DOWN)
        k |= K_UP;
    return k;
}

/* After a message and after a door the original draws the scene once more. */
static void once_more(void)
{
    play.belt = arrest = 0;
    if (shield)
        --shield;
    if (stage_n == 3)
        hooks_pass();
    bodies_pass();
}

void rules_pass(uint8_t keys)
{
    event = 0;
    if (stage_n == 3)
        hooks_pass();
    things_follow();
    player_feel();
    if (!blast)
        clock_pass();
    warm_pass();
    if (stage_n == 0)
        beam_pass();
    else if (stage_n == 3)
        brewery_pass();
    else
        civic_pass();
    moved_x = moved_y = 0;
    shots_pass();
    drop_pass();
    spawn_pass();
    pick_up_pass();
    if (event) {
        once_more();
        return;
    }
    men_pass();
    if (!blast && !finale)
        player_pass(play.swapped ? swap_keys(keys) : keys);
    if (event) {
        if (event != E_LOST)
            once_more();
        return;                         /* the next pass starts from the new place */
    }
    bodies_pass();
    hits_pass();
    if (finale)
        finale_pass();
    else if (blast)
        blast_pass();
    else
        shot_hits_pass();
}

/* For the loop in main memory. */
void *rules_run(void)
{
    rules_pass(keys);
    if (event == E_LOST) {
        life_start();
        new_place = 1;
    } else if (event == E_DOOR)
        new_place = 1;
    return 0;
}

void *rules_open(void)
{
    stage_begin();
    return 0;
}

void *rules_code(void)
{
    code_answer(code_given);
    return 0;
}
