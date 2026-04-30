#include "teacher.h"
#include "include/raylib.h"
#include <math.h>

static float clamp_float(float value, float min, float max) {
    if (value < min) return min;
    if (value > max) return max;
    return value;
}

static void cartesian_features(Robot* robot, NodeEntity* entity, double* x_out, double* y_out) {
    if (!entity) {
        *x_out = 0.5;
        *y_out = 0.5;
        return;
    }

    float dx = entity->position.x - robot->position.x;
    float dy = entity->position.y - robot->position.y;

    *x_out = clamp_float((dx / 750.0f) * 0.5f + 0.5f, 0.0f, 1.0f);
    *y_out = clamp_float((dy / 700.0f) * 0.5f + 0.5f, 0.0f, 1.0f);
}

void teacher_build_inputs(Robot* robot, NodeEntity* food, NodeEntity* danger, double* inputs) {
    cartesian_features(robot, food, &inputs[0], &inputs[1]);
    cartesian_features(robot, danger, &inputs[2], &inputs[3]);
}

void teacher_calculate_expected(Robot* robot, NodeEntity* food, NodeEntity* danger, int area_width, int area_height, double* expected) {
    float target_x = 0.0f;
    float target_y = 0.0f;
    if (food) {
        target_x += food->position.x - robot->position.x;
        target_y += food->position.y - robot->position.y;
    }

    if (danger) {
        float danger_dx = robot->position.x - danger->position.x;
        float danger_dy = robot->position.y - danger->position.y;
        float danger_dist = sqrt(danger_dx * danger_dx + danger_dy * danger_dy);

        if (danger_dist < 190.0f && danger_dist > 0.001f) {
            float weight = 3.0f * (1.0f - danger_dist / 190.0f);
            target_x += (danger_dx / danger_dist) * weight * 220.0f;
            target_y += (danger_dy / danger_dist) * weight * 220.0f;
        }
    }

    if (robot->position.x < 80.0f) target_x += 250.0f;
    if (robot->position.x > area_width - 80.0f) target_x -= 250.0f;
    if (robot->position.y < 80.0f) target_y += 250.0f;
    if (robot->position.y > area_height - 80.0f) target_y -= 250.0f;

    if (fabs(target_x) < 0.001f && fabs(target_y) < 0.001f) {
        expected[0] = 0.5;
        expected[1] = 0.5;
        return;
    }

    float length = sqrt(target_x * target_x + target_y * target_y);
    float ax = target_x / length;
    float ay = target_y / length;

    expected[0] = ax * 0.5f + 0.5f;
    expected[1] = ay * 0.5f + 0.5f;
}
