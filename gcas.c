#include <math.h>
#include "gcas.h"

/* 77 m/s: slowest flying speed of X-Plane's F-14 (150 knots, flaps up) */
double max_g(double speed) {
    double g = (speed / 77) * (speed / 77);
    if (g > 5)
        g = 5;
    return g;
}

/* Meters of height lost if the jet recovers now: roll, wait, pull.
   Speed in m/s, angles in degrees, bank always positive. */
double height_lost(double speed, double angle, double bank) {
    double dt = 0.01;
    double lost = 0;
    double roll_rate = 70;  /* degrees per second, slow end of the flight logs */
    double delay = 0.5;     /* seconds before the pull works, from flight logs */
    while (angle > 0 && lost < 10000) {
        double fall = speed * sin((angle * 3.14159) / 180);
        lost += fall * dt;
        if (bank > 0) {
            double drop = (9.81 * (1 - cos(bank * 3.14159 / 180)) / speed) * 180 / 3.14159;
            angle += drop * dt;
            bank -= roll_rate * dt;
        }
        else if (delay > 0) {
            delay -= dt;
        }
        else {
            double turn = (9.81 * (max_g(speed) - 1) / speed) * 180 / 3.14159;
            angle -= turn * dt;
        }
        speed += 9.81 * sin((angle * 3.14159) / 180) * dt;
    }
    return lost;
}

int data_ok(double height, double speed, double angle, double bank, double g) {
    return height > -100 && height < 30000 &&
           speed >= 0 && speed < 1000 &&
           angle >= -90 && angle <= 90 &&
           bank >= -180 && bank <= 180 &&
           g > -20 && g < 20;
}
