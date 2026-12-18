#include <stdio.h>
#include <math.h>
#include "gcas.h"
#include "xplane.h"

int main(void) {
    Jet jet;
    double extra = 0; /* stick added or removed to reach the g we want */
    int pulling = 0;

    if (!xp_open()) {
        printf("Can't connect to X-Plane\n");
        return 1;
    }

    xp_throttle(1);

    while (xp_read(&jet)) {
        if (!data_ok(jet.height, jet.speed, jet.angle, jet.bank, jet.g)) {
            printf("GCAS: BAD DATA\n");
            if (pulling)
                xp_release();
            pulling = 0;
            continue;
        }

        double left = jet.height - height_lost(jet.speed, jet.angle, fabs(jet.bank));
        printf("height %.0f  speed %.0f  angle %.0f  bank %.0f  left %.0f  g %.1f\n",
               jet.height, jet.speed, jet.angle, jet.bank, left, jet.g);

        if (!pulling && jet.angle > 0 && left < 100) {
            pulling = 1;
            extra = 0;
            xp_take_control();
            printf("GCAS: PULL UP!\n");
        }

        if (pulling) {
            double roll = -jet.bank / 60;
            if (roll > 0.8)
                roll = 0.8;
            if (roll < -0.8)
                roll = -0.8;

            /* 8000: tuned from flight logs to pull about 5 g */
            double pull = 8000 / (jet.speed * jet.speed);
            if (pull > 0.27)
                pull = 0.27;

            /* more stick only when fast: a slow jet would stall */
            double most = jet.speed > 250 ? 0.8 : 0.27;

            if (fabs(jet.bank) > 10)
                xp_stick(roll, 0);
            else {
                extra += 0.003 * (max_g(jet.speed) - jet.g);
                if (extra > most - pull)
                    extra = most - pull;
                if (extra < -pull)
                    extra = -pull;
                xp_stick(0, pull + extra);
            }

            if (jet.angle < -5) {
                pulling = 0;
                xp_release();
                printf("GCAS: your jet again\n");
            }
        }
    }

    if (pulling)
        xp_release();
    printf("X-Plane stopped sending\n");
    return 0;
}
