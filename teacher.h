#ifndef TEACHER_H
#define TEACHER_H

#include "sim.h"

#define TEACHER_INPUTS 4
#define TEACHER_OUTPUTS 2

void teacher_build_inputs(Robot* robot, NodeEntity* food, NodeEntity* danger, double* inputs);
void teacher_calculate_expected(Robot* robot, NodeEntity* food, NodeEntity* danger, int area_width, int area_height, double* expected);

#endif
