#include "timer.h"
#include "lcd.h"
#include "uart.h"
#include "movement.h"
#include "ping.h"
#include "adc.h"
#include <string.h>
#include <math.h>
#include "servo.h"
#include "gyro.h"
#include "music.h"

// Global volatile variables for interrupt data
volatile char uart_data;  
volatile char flag = 0;   

#define THRESHOLD 20
#define OUTLIER 2.5

// --- DATA CLEANING HELPER FUNCTIONS ---
float compute_mean(float arr[], int n) {
    float sum = 0.0;
    int i;
    for (i = 0; i < n; i++) sum += arr[i];
    return sum / n;
}

float compute_std(float arr[], int n, float mean) {
    float sum = 0.0;
    int i;
    for (i = 0; i < n; i++) sum += (arr[i] - mean) * (arr[i] - mean);
    return sqrt(sum / n);
}

void fix_outliers(float arr[], int n) {
    float mean = compute_mean(arr, n);
    float std = compute_std(arr, n, mean);
    int i;
    for (i = 0; i < n; i++) {
        if (fabs(arr[i] - mean) > OUTLIER * std) {
            if (i > 0 && i < n - 1) arr[i] = (arr[i - 1] + arr[i + 1]) / 2.0;
            else if (i > 0) arr[i] = arr[i - 1];
            else if (i < n - 1) arr[i] = arr[i + 1];
        }
    }
}

void group_and_average(float arr[], int n) {
    int start = 0;
    while (start < n) {
        int end = start;
        float sum = arr[start];
        int count = 1;
        while (end + 1 < n && fabs(arr[end + 1] - arr[end]) <= THRESHOLD) {
            end++;
            sum += arr[end];
            count++;
        }
        float avg = sum / count;
        int i;
        for (i = start; i <= end; i++) arr[i] = avg;
        start = end + 1;
    }
}

void clean_data(float arr[], int n) {
    fix_outliers(arr, n);
    group_and_average(arr, n);
}

// --- SCANNING FUNCTIONS ---
void getDistances(float *distances){
    int angle;
    for (angle = 0; angle <= 180; angle = angle + 2) {
        int i;
        float total = 0;
        for (i = 0; i < 3; i++) {
            servo_move(angle);
            int data = adc_read();
            total += data;
        }
        distances[angle / 2] = total / 3;
    }
}


void perform_scan(float distances[]) {
    getDistances(distances);
    clean_data(distances, 91);

    int i;
    char temp[35];

    uart_sendStr("START_SCAN\n");
    for (i = 0; i < 91; i++) {
        sprintf(temp, "%.1f\n", distances[i]);
        uart_sendStr(temp);
    }
    uart_sendStr("END_SCAN\n");
}

void scan_objects(float *distances, int size, int *info) {
    int idTracker = 1;
    int i;
    double smallest = 1000.0; 
    char log_buffer[100];     

    for (i = 4; i < size - 2; i++) {
        if (distances[i-1] <= (distances[i+1] - 300)) {
            int startPos = i;
            // Find end of object
            while ((i < size - 2) && (distances[i - 1] - 300) <= distances[i + 1]) {
                i++;
            }
            
            // Verify with PING at center
            servo_move(startPos + i); 
            timer_waitMillis(1000);
            
//            ping_read();
//            while (state != DONE) {}
//
//            int pulse_cycles;
//            if (falling_time > rising_time) {
//                pulse_cycles = (0xFFFFFF - falling_time) + rising_time;
//                overflows++;
//            } else {
//                pulse_cycles = rising_time - falling_time;
//            }
//
//            double pulse_distance = (double)pulse_cycles / 16000.0; // ms
//            pulse_distance = pulse_distance / 1000.0 / 2.0 * 34000.0; // cm
//            float distance = pulse_distance;
            int ir = adc_read();
            double distance = 9401158.61 * pow(ir, -1.85896) + 6.75407;
            double realWidth = distance * (i - startPos) * (M_PI / 180.0);

            if (realWidth > 2.0 && realWidth < 50.0) { 
                int objectAngle = startPos + i; 
                
                sprintf(log_buffer, "EVENT: Obj %d: W=%.1fcm, %d D=%.1fcm A=%d\n",
                        idTracker, realWidth, i - startPos, distance, objectAngle);
                uart_sendStr(log_buffer);

                if (realWidth < smallest) {
                    info[0] = objectAngle;
                    info[1] = (int)distance;
                    smallest = realWidth;
                }
                idTracker++;
            }
        }
    }
}

void main()
{
    timer_init();
    lcd_init();
    uart_init(115200);
    oi_t *sensor = oi_alloc();
    oi_init(sensor);
    servo_init();
    adc_init();
    ping_init();
    gyro_init();
//    servo_calibrate();

    int info[] = {0, 0};
    char command[10]; 
    int index = 0;
    //int heading = getHeading();
    while (1) {
        char data;
        index = 0;
        
        data = uart_receive();
        while(data != '\n') {
            command[index] = data;
            index++;
            data = uart_receive();
        }
        command[index] = '\n';
        command[index+1] = 0;
        
        lcd_printf("Got: %s", command);

        if (command[0] == 'm') {
            float distances[91];
            perform_scan(distances);
            scan_objects(distances, 91, info);
            
            // Send 'm' to signal Python that the scan AND object detection are 100% done.
            uart_sendStr("m\n"); 
            
        } else if (command[0] == 'h') {
            if (info[1] != 0) {
                if (info[0] < 90) {
                    //turn_clockwise(sensor, 90 - info[0], heading);
                } else if (info[0] >= 90) {
                    //turn_counterclockwise(sensor, info[0] - 90, heading);
                }
                collision_move_forward(sensor, (int)info[1] - 15); 
                info[0] = 0; info[1] = 0;
                uart_sendStr("h\n"); 
            } else {
                float distances[91];
                perform_scan(distances);
                scan_objects(distances, 91, info);
                uart_sendStr("h\n"); 
            }
        } else if (command[0] == 'w') {
            int status = collision_move_forward(sensor, 8);
            
            char temp[10];
            sprintf(temp, "w %d\n", status);
            uart_sendStr(temp);
        } else if (command[0] == 's') {
            move_backward(sensor, 8);
            uart_sendStr("s\n");
        } else if (command[0] == 'd') {
            turn_clockwise(sensor, 45);
            //heading += 90;
            uart_sendStr("d\n");
        } else if (command[0] == 'a') {
            turn_counterclockwise(sensor, 45);
            //heading -= 90;
            uart_sendStr("a\n");
        } else if (command[0] == 'f') {
            turn_counterclockwise(sensor, 180);
            uart_sendStr("f\n");
        } else if (command[0] == 'c') {
            play_song(1);
            uart_sendStr("c\n");
        }
    }
}
