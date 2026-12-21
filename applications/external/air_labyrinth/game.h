#pragma once
#include "engine/engine.h"
#include "engine/sensors/imu.h"

typedef struct {
    Imu* imu;
    bool imu_present;
    bool show_info;
    uint32_t score;
} GameContext;
