/*
 * movement.c
 *
 * Created on: Sep 9, 2025
 * Author: joelchan
 */
#include "open_interface.h"
#include "gyro.h"

// Forward Declarations
void move_forward(oi_t *sensor, int centimeters);
int collision_move_forward(oi_t *sensor, int centimeters);
void move_backward(oi_t *sensor, int centimeters);
void turn_clockwise(oi_t *sensor, int degrees);
void turn_counterclockwise(oi_t *sensor, int degrees);
int checkTol(int value); // Helper for IR/Cliff values

// Wrapper to check if sensor value is "safe" (Floor) vs "unsafe" (Tape/Cliff)
int checkTol(int value) {
    // Defines the safe range for the floor. 
    // Anything outside this range (Too Dark < 200 or Too Bright > 2600) is considered an edge/tape.
    int upperBound = 2600;
    int lowerBound = 200;
    if (value < upperBound && value > lowerBound) {
        return 1; // Safe
    }
    return 0; // Unsafe
}

void move_forward(oi_t *sensor, int centimeters) {
    double sum = 0;
    oi_setWheels(100, 100); // move forward; full speed
    double travel = centimeters * 10;
    while (sum < travel) {
        oi_update(sensor);
        sum += sensor->distance;
    }
    oi_setWheels(0, 0); // stop
}

void move_backward(oi_t *sensor, int centimeters) {
    double sum = 0;
    oi_setWheels(-100, -100); // move backward; full speed
    double travel = centimeters * -10;
    while (sum > travel) {
        oi_update(sensor);
        sum += sensor->distance;
    }
    oi_setWheels(0, 0); // stop
}

int collision_move_forward(oi_t *sensor, int centimeters) {
    double sum = 0; // Tracks distance traveled in mm
    oi_setWheels(100, 100);
    double travel = centimeters * 10;
    
    // Thresholds
    int low_threshold = 200;   // Below this is BLACK/HOLE
    int high_threshold = 2600; // Above this is WHITE/BOUNDARY

    while (sum < travel) {
        oi_update(sensor);
        sum += sensor->distance;

        int status = 0;

        // 1. Check Bump Sensors
        if(sensor->bumpLeft) {
            status = 1; // Left Bump
        }
        else if(sensor->bumpRight) {
            status = 2; // Right Bump
        }
        else {
            // 2. Check Cliff Sensors for BLACK EDGE (Low Value)
            if (sensor->cliffFrontLeftSignal < low_threshold ||
                sensor->cliffFrontRightSignal < low_threshold ||
                sensor->cliffLeftSignal < low_threshold ||
                sensor->cliffRightSignal < low_threshold) {

                status = 3; // BLACK EDGE detected
            }
            // 3. Check Cliff Sensors for WHITE EDGE (High Value)
            else if (sensor->cliffFrontLeftSignal > high_threshold ||
                     sensor->cliffFrontRightSignal > high_threshold ||
                     sensor->cliffLeftSignal > high_threshold ||
                     sensor->cliffRightSignal > high_threshold) {

                status = 4; // WHITE EDGE detected
            }
        }

        // If any collision/edge detected:
        if (status != 0) {
            oi_setWheels(0, 0); // Stop

            // Calculate return distance
            int return_dist_cm = (int)(sum / 10.0);

            // Move backward to return to start
            if (return_dist_cm > 0) {
                move_backward(sensor, return_dist_cm);
            }
            
            return status; // Return the specific error code (1, 2, 3, or 4)
        }
    }
    
    oi_setWheels(0, 0); // Stop normally
    return 0; // Success
}
void turn_clockwise(oi_t *sensor, int degrees) {
    float startHeading = getHeading();

    oi_setWheels(-75, 75);

    while(!turnedRight(startHeading, degrees)){
    }

    oi_setWheels(0, 0);
}

void turn_counterclockwise(oi_t *sensor, int degrees) {
    float startHeading = getHeading();

    oi_setWheels(75, -75);

    while(!turnedLeft(startHeading, degrees)){
    }

    oi_setWheels(0, 0);
}
