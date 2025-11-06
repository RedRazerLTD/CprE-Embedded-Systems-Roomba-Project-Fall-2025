
#ifndef MOVEMENT_H_
#define MOVEMENT_H_
#include "open_interface.h"
double move_forward(oi_t *sensor, double distance, int moveSpeed);
double move_backward(oi_t *sensor, double distance, int moveSpeed);
void move_forward_smart(oi_t *sensor, double distance, int move_speed);

void turn_clockwise(oi_t *sensor, double degrees);
void turn_counterclockwise(oi_t *sensor, double degrees);

#endif
