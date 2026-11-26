#include "layout.h"

#include "battery.h"
#include "bluetooth.h"
#include "display_time.h"
#include "settings.h"

//Reference resolution the original layout was designed for (Pebble Classic / Aplite).
#define BASE_W 144
#define BASE_H 168

static Window *window;

static Layer 
  *time_layer,
  *battery_layer,
  *bluetooth_layer;

//Compute and apply this watchface's layout (position, size, alignment) for
//the given unobstructed screen bounds. Called once at startup, and again
//whenever the unobstructed area changes - e.g. Timeline Quick View sliding
//in/out - so the face always adapts to the currently available space.
//Must be called only after load_text_layers()/load_battery_layers()/
//load_bluetooth_layers() have created their layers and images.
void layout_layers() {
  const GRect bounds = layer_get_unobstructed_bounds(window_get_root_layer(window));

  // bounding box with margins depending on the model
#ifdef PBL_RECT
  const bool vertical_space_available    = bounds.size.h > BASE_H + 10 + 5;
  const bool horizontal_space_available  = bounds.size.w > BASE_W + 10*2;
  const GEdgeInsets margin = GEdgeInsets(
    vertical_space_available    ? 10 : 0, // top
    horizontal_space_available  ? 10 : 0, // right
    vertical_space_available    ? 5  : 0, // bottom
    horizontal_space_available  ? 10 : 0  // left
  );
  const GRect r_drawing_area = grect_inset(bounds, margin);
#else
  const GRect r_drawing_area = grect_inset(bounds, GEdgeInsets(5, 10, 10, 10));
#endif

  time_update_layout(r_drawing_area);

  GRect battery_frame = layer_get_bounds(battery_layer);
  GRect bt_frame = layer_get_bounds(bluetooth_layer);
#ifdef PBL_RECT
  grect_align(&battery_frame, &r_drawing_area, GAlignTopLeft, false);
  battery_frame.origin.x += 3;
  battery_frame.origin.y += 3;
  grect_align(&bt_frame, &r_drawing_area, GAlignTopRight, false);
  bt_frame.origin.x -= 3;
  bt_frame.origin.y += 3;
#else
  // use the window layer so icons don't move on quick view
  const GRect window_layer = grect_inset(layer_get_bounds(window_get_root_layer(window)), GEdgeInsets(10));
  grect_align(&battery_frame, &window_layer, GAlignLeft, false);
  grect_align(&bt_frame, &window_layer, GAlignRight, false);
#endif
  layer_set_frame(battery_layer, battery_frame);
  layer_set_frame(bluetooth_layer, bt_frame);
}

static void window_load(Window *window) {
  //Get the actual usable bounds of this watch's screen (varies by platform:
  //144x168 on Aplite/Basalt/Diorite/Flint, 180x180 round on Chalk, 200x228 on
  //Emery, ...) instead of assuming the old fixed 144x168 Aplite resolution.
  Layer *window_layer = window_get_root_layer(window);
  window_set_background_color(window, current_theme->background);
  GRect bounds = layer_get_unobstructed_bounds(window_layer);

  //Create all layers, then position them for the current bounds.
  time_layer = time_layer_create(bounds);
  layer_add_child(window_layer, time_layer);
  battery_layer = battery_layer_create();
  layer_add_child(window_layer, battery_layer);
  bluetooth_layer = bluetooth_layer_create();
  layer_add_child(window_layer, bluetooth_layer);
  layout_layers();

  const time_t now = time(NULL);
  time_update(localtime(&now));
}

static void window_unload(Window *window) {
  layer_remove_from_parent(time_layer);
  time_layer_destroy();

  layer_remove_from_parent(bluetooth_layer);
  bluetooth_layer_destroy();
  layer_remove_from_parent(battery_layer);
  battery_layer_destroy();
}

void layout_init() {
  window = window_create();
  window_set_window_handlers(window, (WindowHandlers) {
    .load = window_load,
    .unload = window_unload,
  });
  window_stack_push(window, true);

#ifndef PBL_PLATFORM_APLITE
  //Re-run the layout whenever the unobstructed area changes, e.g. Timeline
  //Quick View sliding in/out, so the face adapts to the available space.
  UnobstructedAreaHandlers unobstructed_handlers = {
    .did_change = layout_layers
  };
#endif
  unobstructed_area_service_subscribe(unobstructed_handlers, NULL);
}

void layout_deinit() {
  window_destroy(window);
}
