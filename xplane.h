#ifndef XPLANE_H
#define XPLANE_H

typedef struct {
    double height;
    double speed;
    double angle;
    double bank;
    double g;
} Jet;

int xp_open(void);

int xp_read(Jet *jet);

void xp_take_control(void);
void xp_stick(double roll, double pitch);
void xp_release(void);

void xp_throttle(double amount);

#endif
