#ifndef GCAS_H
#define GCAS_H

double max_g(double speed);

double height_lost(double speed, double angle, double bank);

int data_ok(double height, double speed, double angle, double bank, double g);
#endif
