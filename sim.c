#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "gcas.h"

#define RAD (3.14159 / 180)
#define DIVES 500

#define ROLL_RATE 80
#define PULL_DELAY 0.5

double between(double low, double high) {
    return low + (high - low) * rand() / RAND_MAX;
}

double fly_dive(double height, double speed, double angle, double bank) {
    double dt = 0.01;
    double delay = PULL_DELAY;
    int pulling = 0;

    for (int step = 0; height > 0 && angle > 0; step++) {
        if (step % 4 == 0 && height - height_lost(speed, angle, bank) < 100)
            pulling = 1;

        if (pulling && bank > 0) {
            angle += 9.81 * (1 - cos(bank * RAD)) / speed / RAD * dt;
            bank -= ROLL_RATE * dt;
        }
        else if (pulling && delay > 0) {
            delay -= dt;
        }
        else if (pulling) {
            angle -= 9.81 * (max_g(speed) - 1) / speed / RAD * dt;
        }

        height -= speed * sin(angle * RAD) * dt;
        speed += 9.81 * sin(angle * RAD) * dt;
    }
    return height > 0 ? height : 0;
}

int main(void) {
    int saved = 0;
    double worst = 1e9;

    for (int i = 0; i < DIVES; i++) {
        double speed = between(120, 250);
        double angle = between(10, 60);
        double bank = between(0, 180);
        double height = height_lost(speed, angle, bank) + between(150, 1000);

        double lowest = fly_dive(height, speed, angle, bank);
        if (lowest > 0)
            saved++;
        else
            printf("CRASH: height %.0f  speed %.0f  angle %.0f  bank %.0f\n",
                   height, speed, angle, bank);
        if (lowest < worst)
            worst = lowest;
    }

    printf("%d of %d saved, lowest save %.0f m\n", saved, DIVES, worst);
    return saved == DIVES ? 0 : 1;
}
