#pragma once

#include <pebble.h>

Layer *time_layer_create(GRect bounds);
void time_layer_destroy();

void time_update_layout(GRect bounds);

void time_update(const struct tm *time);
