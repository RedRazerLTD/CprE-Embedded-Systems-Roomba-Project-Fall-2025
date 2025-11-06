#include <movement.h>
#include "Timer.h"
#include <string.h>
#include "Timer.h"
#include "lcd.h"
#include "open_interface.h"

#define ANGLE_ADJUST 15
#define BUMP_BACK 150
#define BUMP_SIDE 250


double move_forward(oi_t *sensor, double distance, int moveSpeed){
    double sum = 0;
        oi_setWheels(moveSpeed, moveSpeed); // move forward
        while (sum < distance) { // the distance is the value being used in the while loop compared to the sum Ex. (sum < [VALUE OF DISTANCE])
            oi_update(sensor);
            sum += sensor->distance;
        }
        oi_setWheels(0,0); //stop
        return sum;
}

double move_backward(oi_t *sensor, double distance, int moveSpeed){
    double sum = 0;
        oi_setWheels(-moveSpeed, -moveSpeed); // move backward
        while (sum < distance) { // the distance is the value being used in the while loop compared to the sum Ex. (sum < [VALUE OF DISTANCE])
            oi_update(sensor);
            sum -= sensor->distance;
        }
        oi_setWheels(0,0);
        return sum;
}

void turn_clockwise(oi_t *sensor, double degrees){
        degrees -= ANGLE_ADJUST;
        double sumAng = 0;
        oi_setWheels(-250, 250); // clockwise
        while (sumAng < degrees) {
            oi_update(sensor);
            sumAng -= sensor->angle;
        }
        oi_setWheels(0,0);
}

 void turn_counterclockwise(oi_t *sensor, double degrees){
         degrees -= ANGLE_ADJUST;
         double sumAng = 0;
         oi_setWheels(250, -250); // counter_clockwise
         while (sumAng < degrees) {
             oi_update(sensor);
             sumAng += sensor->angle;
         }
         oi_setWheels(0,0);
 }
 void move_forward_smart(oi_t *sensor, double distance, int move_speed)
 {
     double dist_moved = 0;
     int r_bump_status = 0;
     int l_bump_status = 0;
     oi_setWheels(move_speed, move_speed);

     while(dist_moved < distance)
     {
         oi_update(sensor); //update sensor data
         dist_moved += sensor -> distance; //update distance value
         r_bump_status = sensor -> bumpRight; //update the value of the right bump sensor
         l_bump_status = sensor -> bumpLeft; //update the value of the left bump sensor

         if (l_bump_status != 0 && r_bump_status != 0) {  // Both bumpers triggered
                     oi_setWheels(0, 0); // stop
                     move_backward(sensor, BUMP_BACK, 125); // backup after hitting obstacle
                     dist_moved -= BUMP_BACK; // add distance backed up to total distance covered

                     turn_clockwise(sensor, 90); // turn 90 degrees clockwise to pick a direction

                     move_forward(sensor, BUMP_SIDE, 125); // move laterally to avoid the obstacle

                     turn_counterclockwise(sensor, 90); // turn 90 degrees counterclockwise to resume original orientation

                     oi_setWheels(move_speed, move_speed); // resume forward movement
                 }

         // Left bumper triggered
                 else if (l_bump_status != 0) {
                     oi_setWheels(0, 0); // stop
                     move_backward(sensor, BUMP_BACK, 125); // backup after hitting obstacle
                     dist_moved -= BUMP_BACK; // add distance backed up to total distance covered

                     turn_clockwise(sensor, 90); // turn to the right to move away from the obstacle
                     move_forward(sensor, BUMP_SIDE, 125); // move laterally to avoid the obstacle

                     turn_counterclockwise(sensor, 90); // turn back to face original direction
                     oi_setWheels(move_speed, move_speed); // resume forward movement

                     // Clear bump status to prevent double loop
                     while (sensor->bumpLeft != 0) {
                         oi_update(sensor); // keep updating until left bumper is clear
                     }
                 }
                 // Right bumper triggered
                 else if (r_bump_status != 0) {
                     oi_setWheels(0, 0); // stop
                     move_backward(sensor, BUMP_BACK, 125); // backup after hitting obstacle
                     dist_moved -= BUMP_BACK; // add distance backed up to total distance covered

                     turn_counterclockwise(sensor, 90); // turn to the left to move away from the obstacle
                     move_forward(sensor, BUMP_SIDE, 125); // move laterally to avoid the obstacle

                     turn_clockwise(sensor, 90); // turn back to face original direction
                     oi_setWheels(move_speed, move_speed); // resume forward movement

                     // Clear bump status to prevent double loop
                     while (sensor->bumpRight != 0) {
                         oi_update(sensor); // keep updating until right bumper is clear
                     }
                 }
             }

             oi_setWheels(0, 0); // stop after covering the desired distance
}
