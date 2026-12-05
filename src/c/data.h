#pragma once
#include <pebble.h>
#include "layout.h"

typedef enum {
  DATA_SOURCE_BATTERY = 0,
  DATA_SOURCE_STEPS = 1,
  DATA_SOURCE_SLEEP = 2,
  DATA_SOURCE_WEATHER_TEMP = 3,
  DATA_SOURCE_WEATHER_COND = 4,
  DATA_SOURCE_WEATHER = 5,
  DATA_SOURCE_HEART_RATE = 6,
  DATA_SOURCE_DATE = 7,
  DATA_SOURCE_BLUETOOTH = 9,
  DATA_SOURCE_ACTIVE_MINUTES = 10,
  DATA_SOURCE_AQI = 16,
  DATA_SOURCE_UV = 17,
  DATA_SOURCE_AQI_UV = 18,
  DATA_SOURCE_BEATS = 21,
  DATA_SOURCE_SHORT_DATE = 22,
  DATA_SOURCE_FULL_DATE = 23,
  DATA_SOURCE_STEPS_BAR = 24,
  DATA_SOURCE_BATTERY_BAR = 25,
  DATA_SOURCE_HUMIDITY = 26,
  DATA_SOURCE_WEATHER_FULL = 27,
  DATA_SOURCE_WEATHER_PCP = 28,
  DATA_SOURCE_TEMP_HIGH_LOW = 30,
  DATA_SOURCE_QUIET_TIME = 31,
  DATA_SOURCE_BT_QT = 32,
  DATA_SOURCE_WIND = 34,
  DATA_SOURCE_HUM_PCP = 35,
  DATA_SOURCE_SOLAR_HOUR_ANGLE = 36,
  DATA_SOURCE_SOLAR_ELEVATION = 37,
  DATA_SOURCE_SOLAR_POSITION = 38,
  DATA_SOURCE_WEEK_NUMBER = 33,
  // The user's Pebble complications (Pebble app: Settings, Plugins,
  // Complications), entry 1 to 5 of that list.
  DATA_SOURCE_PLUGIN_1 = 39,
  DATA_SOURCE_PLUGIN_2 = 40,
  DATA_SOURCE_PLUGIN_3 = 41,
  DATA_SOURCE_PLUGIN_4 = 42,
  DATA_SOURCE_PLUGIN_5 = 43,
  // Retired ids: 8 (DAY_NAME), 11 (SUNRISE), 12 (SUNSET), 13 (HIGH_TEMP),
  // 14 (LOW_TEMP), 15 (HIGH_LOW_TEMP), 19 (UTC_OFFSET), 29 (SUN_TIMES).
  DATA_SOURCE_EMPTY = 20
} ComplicationDataSource;

// Charge bands, as percentages. Above LOW the battery is healthy; at or below
// CRIT it is critical. Both the color logic and the decision to draw a status
// band read these, so a bar and a band can never disagree about one reading.
#define BATTERY_LOW_PCT 24
#define BATTERY_CRIT_PCT 14

// Goals are constants, not settings — the face has an opinion (AGENTS.md),
// and every progress readout shares these.
#define STEP_GOAL 10000
#define SLEEP_GOAL_S (8 * 3600)
#define ACTIVE_MINUTES_GOAL 30

// --- System state ---
extern int s_battery_level;
extern bool s_battery_charging;
extern bool s_connected;
extern bool s_quiet_time_active;

// --- Health readings (sentinels: steps/sleep/active minutes -1, heart rate 0) ---
extern int s_step_count;
extern int s_sleep_seconds;
extern int s_heart_rate;
extern int s_active_minutes;

// --- Weather readings; the wire contract is messaging.c's field table ---
// No-data sentinels: temperatures read WEATHER_TEMP_NONE, every other weather
// reading (including the extreme hours) WEATHER_NONE. Formatters render both
// as "--".
#define WEATHER_TEMP_NONE (-999)
#define WEATHER_NONE (-1)
extern int s_weather_temp;
extern int s_weather_cond_code;  // WMO weather code; WEATHER_NONE indicates no data
extern int s_weather_aqi;
extern int s_weather_uv;
extern int s_weather_humidity;
extern int s_weather_wind_direction;
extern int s_weather_wind_speed;
extern int s_weather_pcp;
extern int s_precip_now;
// UTC epoch seconds (int32, as on the wire) the weather above was fetched at;
// 0 when there is none.
extern int s_weather_stamp;

// While precipitating and metric, the PCP readout shows the observed rate
// instead of the forecast probability — the guess is settled.
bool weather_shows_precip_amount(void);
// The face's word for a WMO weather code ("--" when unmapped), and whether
// the code's family precipitates.
const char* weather_cond_word(int code);
bool weather_cond_precipitating(int code);
extern int s_temp_high;
extern int s_temp_low;
extern int s_temp_high_tmrw;  // tomorrow's daily max; WEATHER_TEMP_NONE indicates no data
extern int s_temp_low_tmrw;   // tomorrow's daily min; WEATHER_TEMP_NONE indicates no data
// Location-local hours of each day's extremes, 0-23; WEATHER_NONE unknown.
extern int s_hi_hour_today;
extern int s_lo_hour_today;
extern int s_hi_hour_tmrw;
extern int s_lo_hour_tmrw;
// Watch-local wall hour 0-23, refreshed in refresh_state(); drives the rollover.
extern int s_wall_hour;
// Unit-aware temperature spelling (imperial prints the letter and signs
// negatives only; metric always signs and letters). The registry's temp
// formatters and format_strip_temp share it.
void format_temp(char* buf, size_t len, int temp, bool with_unit);

// The HI/LO pair as shown: each cell is the next occurrence of its kind,
// sooner event left. Colors and the frame stub swap read the same helpers
// below, so value, color, and captions never disagree.
void format_high_low(char* buf, size_t len);
int high_low_displayed_high(void);
bool high_low_hi_leads(void);
// Timeline Quick View: true while the system overlay covers the bottom slot
// row. Written only by the UnobstructedArea handler in main.c.
extern bool s_quick_view_active;

extern int s_date_day;
extern int s_beats;
extern int s_week_number;
// Where the watch is, in hundredths of a degree east of Greenwich, as the
// phone last reported it; LONGITUDE_NONE until it has. Not a weather reading:
// a position doesn't go stale, so it is persisted and kept apart from the
// weather cache and its expiry.
#define LONGITUDE_NONE (-99999)
extern int s_longitude;
// Meaningful only while s_longitude is known.
extern int s_solar_hour_angle;
// Degrees north, in hundredths; kept like s_longitude.
#define LATITUDE_NONE (-99999)
extern int s_latitude;
// Hundredths of a degree; meaningful only while both coordinates are known.
extern int s_solar_elevation;
bool location_known(void);

// The date as last formatted by refresh_state(); drawn on the canvas so the
// weekday can carry its own color. The short form drops the year so it fits a
// top slot, and is the value behind DATA_SOURCE_SHORT_DATE.
extern char s_date_display[64];
extern char s_short_date_display[16];

// The clock as last formatted by refresh_state(); drawn on the canvas. The
// 12h style has no leading zero.
extern char s_time_text[8];

// Units option values; Clay sends them as strings, messaging.c's
// tuple_get_int parses them to ints.
#define UNITS_IMPERIAL 0
#define UNITS_METRIC 1

extern int s_settings_theme;
extern int s_settings_night_theme;  // 0 = off, else a theme setting value
extern int s_settings_units;
extern int s_settings_date_format;
extern int s_settings_short_date_format;
extern int s_settings_dow_position;
// The CRT overlay's effects, each its own switch (1 = on); visual only — they
// never change what any slot monitors. Aberration is the RGB fringing;
// curvature bends the picture and darkens the corners; degauss is the strike
// at backlight-on, which always shows its own fringing and wobble.
extern int s_settings_crt_aberration;
extern int s_settings_crt_curvature;
extern int s_settings_crt_degauss;
// The degauss strike's sound, 0-100; 0 = silent. Needs the strike itself on.
extern int s_settings_degauss_volume;
// Sent with every weather request: the phone sizes the UV/PCP maxima's
// reduction window with it, which happens before the wire.
extern int s_settings_weather_window;
// The hourly POST beep, 0-100; 0 = off.
extern int s_settings_chime_volume;

// Face geometry (margins, slot rects, TIME window, clock layer) lives in
// layout.h.

#define NUM_SLOTS 6
// Slot positions double as the persisted SLOT_* identities; never reorder.
#define SLOT_IDX_TOP_LEFT 0
#define SLOT_IDX_TOP_RIGHT 1
#define SLOT_IDX_BOTTOM_LEFT 2
#define SLOT_IDX_BOTTOM_CENTER 3
#define SLOT_IDX_BOTTOM_RIGHT 4
#define SLOT_IDX_CENTER 5
typedef struct {
  GRect box_rect;
  ComplicationDataSource source;
} ComplicationSlot;

extern ComplicationSlot s_complication_slots[NUM_SLOTS];

// --- Pebble complications ---
// One entry of the user's list as the phone last sent it: the plugin's shapes
// the face can show, in the font's glyphs and whole hundredths. The watch
// picks one to show (complication.c's fmt_plugin). A window's title
// (s_slot_label) overrides the entry's label.
#define PLUGIN_COUNT 5
// 22 cells (a centre window), two bytes for a degree sign.
#define PLUGIN_TEXT_LEN 48
#define PLUGIN_UNIT_LEN 8
#define PLUGIN_LABEL_LEN 8
// The centre window's title width in cells, and a NUL.
#define SLOT_LABEL_LEN 24
#define PLUGIN_STATE_NONE -1
typedef struct {
  char text[PLUGIN_TEXT_LEN];
  char unit[PLUGIN_UNIT_LEN];
  char label[PLUGIN_LABEL_LEN];  // from the property's name
  int32_t value;                 // hundredths, valid with has_value
  int32_t min;                   // hundredths, valid with has_range
  int32_t max;
  int32_t time;   // epoch seconds, 0 for none
  int32_t stamp;  // when the watch last heard it, 0 for never
  int8_t state;   // PLUGIN_STATE_NONE, 0 or 1
  bool has_value;
  bool has_range;
} PluginReading;
extern PluginReading s_plugin[PLUGIN_COUNT];
extern char s_slot_label[NUM_SLOTS][SLOT_LABEL_LEN];

// Which list entry (0-based) a source shows; -1 for every other source.
int plugin_index(ComplicationDataSource source);

// The single arrow for a wind blowing FROM `deg` (meteo bearing); the face
// points the way the wind goes. "--" on any negative bearing.
const char* wind_direction_arrow(int deg);
// The wind readout: "↗ 12 m/s" / "↗ 45 mph" wide; narrow windows pass
// with_unit=false and drop the unit. Either half may be absent; "--" when
// neither exists.
void format_wind(char* buf, size_t len, bool with_unit);
// Speed portion alone: "N", "N m/s", or "N mph"; "" when there is no
// reading. Owns the display clamp and the unit label for every consumer.
void format_wind_speed(char* buf, size_t len, bool with_unit);
// One of the four DateFormat bodies with the weekday attached per
// `dow_position`. `short_format` only matters for DATE_FORMAT_SHORT.
void format_date_string(int format, int short_format, int dow_position, struct tm* tick_time,
                        char* buffer, int buf_size);

// Always the year-less form, whatever DATE_FORMAT is set to — this is what the
// short date complication renders.
void format_short_date_string(int short_format, int dow_position, struct tm* tick_time,
                              char* buffer, int buf_size);

// The centre strip's temperature chip spends its fixed cells differently per
// unit: metric always signs and drops the unit letter to fund the sign cell;
// imperial keeps the letter (below-zero F is rare, so its sign is no extra
// column in practice). Sentinel renders like the atomic source.
void format_strip_temp(char* buf, int buf_size);

// Weekdays are always the 3-letter abbreviation strftime's %a produces.
#define DOW_LEN 3

// SETTINGS_DATE_FORMAT — the date body, examples for Thursday 31 Dec 1970.
typedef enum {
  DATE_FORMAT_ISO = 0,    // 1970-12-31
  DATE_FORMAT_DOS = 1,    // 31-12-1970
  DATE_FORMAT_TEXT = 2,   // DECEMBER 31st, 1970
  DATE_FORMAT_SHORT = 3,  // the year-less short form
} DateFormat;

// SETTINGS_SHORT_DATE_FORMAT — the order of the year-less form.
typedef enum {
  SHORT_DATE_MONTH_DAY = 0,  // 12-31
  SHORT_DATE_DAY_MONTH = 1,  // 31-12
} ShortDateFormat;

// SETTINGS_DOW_POSITION — where the weekday goes, on every date the face draws.
typedef enum {
  DOW_BEFORE = 0,  // THU 1970-12-31
  DOW_AFTER = 1,   // 1970-12-31 THU
  DOW_HIDDEN = 2,  // 1970-12-31
} DowPosition;

// Where the weekday sits in a formatted date, or -1 when it is hidden — which
// is also the signal not to accent it.
int date_dow_offset(int dow_position, const char* formatted);
// `formatted` without its weekday and the space beside it, for slots too
// narrow to carry both.
void date_strip_dow(int dow_position, const char* formatted, char* out, int out_size);
int compute_beats(time_t utc);
int compute_solar_hour_angle(time_t utc, int longitude_centi);
int compute_solar_elevation(time_t utc, int latitude_centi, int longitude_centi);
int iso_week_number(int year, int yday, int wday);
void to_upper_str(char* str);
