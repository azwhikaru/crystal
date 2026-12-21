#ifndef SETTINGS_H
#define SETTINGS_H

#include "storage/storage.h"
#include <stddef.h>
#include <stdlib.h>

#define GRAVITY_MIN        1.0
#define GRAVITY_MAX        100.0
#define PLANETS_MIN        1
#define PLANETS_MAX        8
#define LAUNCH_MIN         0.10
#define LAUNCH_MAX         5.00
#define GRID_SPEED_MIN     1.0
#define GRID_SPEED_MAX     32.0
#define GRID_SPACING_MIN   1
#define GRID_SPACING_MAX   32
#define TRAIL_MIN          0
#define TRAIL_MAX          5
#define ASTEROID_SPEED_MIN 1
#define ASTEROID_SPEED_MAX 5
#define DEBRIS_MIN         0
#define DEBRIS_MAX         50


typedef struct {
    double gravity_force;
    size_t num_planets;
    double launch_interval;
    double grid_speed;
    size_t grid_spacing;
    size_t trail_duration;
    size_t asteroid_speed;
    size_t debri_count;
} Settings;

static const Settings DEFAULT_SETTINGS = {
    .gravity_force = 50.0,
    .num_planets = 3,
    .launch_interval = 1.0,
    .grid_speed = 16,
    .grid_spacing = 16,
    .trail_duration = 1,
    .asteroid_speed = 2,
    .debri_count = 10,
};

Settings settings;

static void settings_load() {
    Storage* storage = furi_record_open(RECORD_STORAGE);
    File* file = storage_file_alloc(storage);
    if(storage_file_open(file, "/ext/spground.cfg", FSAM_READ, FSOM_OPEN_EXISTING)) {
        char buf[256] = {0};
        size_t count = storage_file_read(file, buf, sizeof(buf) - 1);
        if(count < sizeof(buf) - 1) {
            long values[8];
            const char* start = buf;
            size_t index = 0;
            for(; index < COUNT_OF(values); ++index) {
                char* end;
                values[index] = strtol(start, &end, 10);
                if(end == start) break;
                start = end;
            }
            if(index == COUNT_OF(values)) {
                settings.gravity_force = CLAMP(values[0] / 1000.0, GRAVITY_MAX, GRAVITY_MIN);
                settings.num_planets = CLAMP(values[1], PLANETS_MAX, PLANETS_MIN);
                settings.launch_interval = CLAMP(values[2] / 1000.0, LAUNCH_MAX, LAUNCH_MIN);
                settings.grid_speed = CLAMP(values[3] / 1000.0, GRID_SPEED_MAX, GRID_SPEED_MIN);
                settings.grid_spacing = CLAMP(values[4], GRID_SPACING_MAX, GRID_SPACING_MIN);
                settings.trail_duration = CLAMP(values[5], TRAIL_MAX, TRAIL_MIN);
                settings.asteroid_speed = CLAMP(values[6], ASTEROID_SPEED_MAX, ASTEROID_SPEED_MIN);
                settings.debri_count = CLAMP(values[7], DEBRIS_MAX, DEBRIS_MIN);
            }
        }

        storage_file_close(file);
    }
    storage_file_free(file);
    furi_record_close(RECORD_STORAGE);
}

void settings_clear() {
    settings = DEFAULT_SETTINGS;
}

void settings_init() {
    settings_clear();
    settings_load();
}

void settings_save() {
    Storage* storage = furi_record_open(RECORD_STORAGE);
    File* file = storage_file_alloc(storage);
    if(storage_file_open(file, "/ext/spground.cfg", FSAM_WRITE, FSOM_CREATE_ALWAYS)) {
        char buf[256];
        int n = snprintf(
            buf,
            sizeof(buf),
            "%d %d %d %d %d %d %d %d",
            (int)(settings.gravity_force * 1000 + (double)0.5),
            (int)settings.num_planets,
            (int)(settings.launch_interval * 1000 + (double)0.5),
            (int)(settings.grid_speed * 1000 + (double)0.5),
            (int)settings.grid_spacing,
            (int)settings.trail_duration,
            (int)settings.asteroid_speed,
            (int)settings.debri_count);
        if(n > 0 && (size_t)n < sizeof(buf)) {
            storage_file_write(file, buf, n);
        }
        storage_file_close(file);
    }
    storage_file_free(file);
    furi_record_close(RECORD_STORAGE);
}

#endif
