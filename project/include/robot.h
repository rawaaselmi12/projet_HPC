#ifndef ROBOT_H
#define ROBOT_H

typedef struct {
    int id;
    int x, y;
    int tx, ty;
} Robot;

void robot_move_toward_target(Robot *r);

#endif

