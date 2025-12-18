#include "../include/robot.h"

void robot_move_toward_target(Robot *r) {
    if (r->x < r->tx) r->x++;
    else if (r->x > r->tx) r->x--;

    if (r->y < r->ty) r->y++;
    else if (r->y > r->ty) r->y--;
}

