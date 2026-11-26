#include "display_time.h"

#include "settings.h"

//Reference resolution the original layout was designed for (Pebble Classic / Aplite).
#define BASE_W 144
#define BASE_H 168

static Layer *time_layer;

static TextLayer
  *minuteLayer_2longlines,
  *minuteLayer_2biglines,
  *hourLayer,
  *dateLayer;

static void update_time_text_2_long_lines(const char* minutes, const char* hours, const char* date) {
  layer_set_hidden(text_layer_get_layer(minuteLayer_2longlines), false);
  layer_set_hidden(text_layer_get_layer(minuteLayer_2biglines), true);
  text_layer_set_text(minuteLayer_2longlines, minutes);
  text_layer_set_text(hourLayer, hours);
  text_layer_set_text(dateLayer, date);
}

static void update_time_text_2_big_lines(const char* minutes, const char* hours, const char* date) {
  layer_set_hidden(text_layer_get_layer(minuteLayer_2longlines), true);
  layer_set_hidden(text_layer_get_layer(minuteLayer_2biglines), false);
  text_layer_set_text(minuteLayer_2biglines, minutes);
  text_layer_set_text(hourLayer, hours);
  text_layer_set_text(dateLayer, date);
}

static void (*drawBigTextIfPossible)(const char* minutes, const char* hours, const char* date) = update_time_text_2_big_lines;

Layer *time_layer_create(GRect bounds) {
  time_layer = layer_create(bounds);

  //Load Fonts
  GFont bitham          = fonts_get_system_font(FONT_KEY_BITHAM_42_LIGHT);
  GFont bithamBold      = fonts_get_system_font(FONT_KEY_BITHAM_42_BOLD);
  GFont dateFont        = fonts_get_system_font(FONT_KEY_GOTHIC_18);
  ResHandle robotoLight = resource_get_handle(RESOURCE_ID_FONT_ROBOTO_LIGHT_34);

  //Actual position/size/alignment is applied by later in time_update_bounds();
  //GRectZero here is just a valid placeholder for text_layer_create().
  minuteLayer_2longlines = text_layer_create(GRectZero);
  text_layer_set_background_color(minuteLayer_2longlines, GColorClear);
  text_layer_set_font(minuteLayer_2longlines, fonts_load_custom_font(robotoLight));
  layer_add_child(time_layer, text_layer_get_layer(minuteLayer_2longlines));

  minuteLayer_2biglines = text_layer_create(GRectZero);
  text_layer_set_background_color(minuteLayer_2biglines, GColorClear);
  text_layer_set_font(minuteLayer_2biglines, bitham);
  layer_add_child(time_layer, text_layer_get_layer(minuteLayer_2biglines));

  // Configure Hour Layer
  hourLayer = text_layer_create(GRectZero);
  text_layer_set_background_color(hourLayer, GColorClear);
  text_layer_set_font(hourLayer, bithamBold);
  layer_add_child(time_layer, text_layer_get_layer(hourLayer));
  layer_set_clips(text_layer_get_layer(hourLayer), true);

  // Configure DateLayer
  dateLayer = text_layer_create(GRectZero);
  text_layer_set_background_color(dateLayer, GColorClear);
  text_layer_set_font(dateLayer, dateFont);
  text_layer_set_text_alignment(dateLayer, GTextAlignmentCenter);
  layer_add_child(time_layer, text_layer_get_layer(dateLayer));
  layer_set_hidden(text_layer_get_layer(dateLayer), !key_indicator_date);

  time_update_layout(bounds);

  return time_layer;
}

void time_layer_destroy() {
  layer_destroy(time_layer);
  text_layer_destroy(minuteLayer_2longlines);
  text_layer_destroy(minuteLayer_2biglines);
  text_layer_destroy(hourLayer);
  text_layer_destroy(dateLayer);
}

void time_update_layout(GRect bounds) {
  //Get alignment. On round displays (Chalk) right/left aligned text can run
  //into the curved bezel, so text is centered there instead.
#ifdef PBL_ROUND
  const GTextAlignment text_align = GTextAlignmentCenter;
  const GAlign box_align = GAlignCenter;
#else
  const GTextAlignment text_align = key_indicator_text_align;
  GAlign box_align;
  switch (key_indicator_text_align) {
  case 0:
    box_align = GAlignBottomLeft;
    break;
  case 1:
    box_align = PBL_IF_RECT_ELSE(GAlignBottom, GAlignCenter);
    break;
  case 2:
  default:
    box_align = GAlignBottomRight;
    break;
  };
#endif

  // Hacky way in order to squeeze the text for small displays with quick view some more
  const bool we_need_every_pixel = bounds.size.h < BASE_H;
  drawBigTextIfPossible = we_need_every_pixel ? update_time_text_2_long_lines : update_time_text_2_big_lines;
  
  GRect r_text_area = (GRect) {
    .origin = GPointZero,
    .size = { BASE_W, BASE_H - 10 }
  };
  grect_align(&r_text_area, &bounds, box_align, false);

  // Minute Layers
  text_layer_set_text_alignment(minuteLayer_2longlines, text_align);
  layer_set_frame(text_layer_get_layer(minuteLayer_2longlines), grect_inset(r_text_area, GEdgeInsets(we_need_every_pixel ? 51 : 44, 0, 0, 0)));
  text_layer_set_text_color(minuteLayer_2longlines, current_theme->minutes);
  
  text_layer_set_text_alignment(minuteLayer_2biglines, text_align);
  layer_set_frame(text_layer_get_layer(minuteLayer_2biglines), grect_inset(r_text_area, GEdgeInsets(we_need_every_pixel ? 30 : 23, 0, 0, 0)));
  text_layer_set_text_color(minuteLayer_2biglines, current_theme->minutes);

  // Hour Layer
  text_layer_set_text_alignment(hourLayer, text_align);
  layer_set_frame(text_layer_get_layer(hourLayer), grect_inset(r_text_area, GEdgeInsets(we_need_every_pixel ? 116 : 109, 0, 0, 0)));
  text_layer_set_text_color(hourLayer, current_theme->hours);

  // Date
  GRect date_frame = (GRect) {
    .origin = GPointZero,
    .size = GSize(50, 18)
  };
  grect_align(&date_frame, &bounds, GAlignTop, false);
  date_frame.origin.y -= 5;
  layer_set_frame(text_layer_get_layer(dateLayer), date_frame);
  text_layer_set_text_color(dateLayer, current_theme->date);
}

void time_update(const struct tm *time) {
  //Hour Texts
  static const char *const hour_string[] = {
    "zwölf", "eins", "zwei", "drei", "vier", "fünf", "sechs", "sieben", "acht", "neun", "zehn", "elf"
   };

  //Minute Texts
  static const char *const minute_string[] = {
    /*  0 -  4 */ "\npunkt", "eins\nnach", "zwei\nnach", "drei\nnach", "vier\nnach",
    /*  5 -  9 */ "fünf\nnach", "sechs\nnach", "sieben\nnach", "acht\nnach", "neun\nnach",
    /* 10 - 14 */ "zehn\nnach", "elf\nnach", "zwölf\nnach", "dreizehn nach", "vierzehn nach",
    /* 15 - 19 */ "viertel nach", "sechzehn nach", "siebzehn nach", "achtzehn nach", "neunzehn nach",
    /* 20 - 24 */ "zwanzig nach","neun\nvor halb", "acht\nvor halb", "sieben\nvor halb", "sechs\nvor halb",
    /* 25 - 29 */ "fünf\nvor halb", "vier\nvor halb", "drei\nvor halb", "zwei\nvor halb", "eins\nvor halb",
    /* 30 - 34 */ "\nhalb", "eins\nnach halb", "zwei\nnach halb", "drei\nnach halb", "vier\nnach halb",
    /* 35 - 39 */ "fünf\nnach halb", "sechs\nnach halb", "sieben\nnach halb", "acht\nnach halb", "neun\nnach halb",
    /* 40 - 44 */ "zwanzig vor", "neunzehn vor", "achtzehn vor", "siebzehn vor", "sechzehn vor",
    /* 45 - 49 */ "viertel vor", "vierzehn vor", "dreizehn vor", "zwölf\nvor", "elf\nvor",
    /* 50 - 54 */ "zehn\nvor", "neun\nvor", "acht\nvor", "sieben\nvor", "sechs\nvor",
    /* 55 - 60 */ "fünf\nvor", "vier\nvor", "drei\nvor", "zwei\nvor", "eins\nvor", "kurz vor"
  };
  // special cases
  static const char *const dreiviertel = "drei-\nviertel";
  static const char *const viertel = "viertel";

  //Day of week texts
  static const char *const day_string[] = {
    "so", "mo", "di", "mi", "do", "fr", "sa"
  };
  
  // Set Time
  const int hour	= time->tm_hour;
  int       min		= time->tm_min;
  const int mday	= time->tm_mday; //day of the month
  const int wday	= time->tm_wday; //day of week (0=sunday, 1=monday, etc.)

  //Fuzzy mode, e. g. say "fünf nach drei" when it's actually already 15:07.
  if (key_indicator_fuzzy) {
	static const int delta[] = {
		0,		// 0    5
		-1,		// 1    6
		-2,		// 2    7
		2,		// 3    8
		1,		// 4    9
	};
	min += delta[min%5];
  }

  const char *minutes_text = minute_string[min];
  const char *hours_text = min <= 20 ? hour_string[hour % 12] : hour_string[(hour + 1) % 12];

  //Override with Special minute texts
  if (!key_indicator_text_nrw && min == 45) {
    minutes_text = dreiviertel;
  } else if (key_indicator_text_wien && min == 15) {
    minutes_text = viertel;
    hours_text = hour_string[(hour + 1) % 12];
  }
  
  // Weekday
  static char staticDateText[5+1];
  snprintf(staticDateText, sizeof(staticDateText), "%s %i", day_string[wday], mday);

  if (min < 13 || min > 48 || min%15 == 0) {
    drawBigTextIfPossible(minutes_text, hours_text, staticDateText);
  } else {
    update_time_text_2_long_lines(minutes_text, hours_text, staticDateText);
  }
}
