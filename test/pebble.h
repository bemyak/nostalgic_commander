#pragma once

#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <stdlib.h>

#define PBL_COLOR 1
#define PBL_HEALTH 1
#define PBL_DISPLAY_WIDTH 200
#define PBL_DISPLAY_HEIGHT 228

// --- Types ---
typedef struct Window Window;
typedef struct Layer Layer;
typedef struct GContext GContext;
typedef struct DictionaryIterator DictionaryIterator;
typedef void AppTimer;

typedef struct {
  int16_t x;
  int16_t y;
} GPoint;
typedef struct {
  int16_t w;
  int16_t h;
} GSize;
typedef struct {
  GPoint origin;
  GSize size;
} GRect;

// Minimal GBitmap stand-in: enough of the real struct for framebuffer
// capture — bounds for geometry, data for the pixel bytes the CRT shader
// reads and rewrites.
typedef struct GBitmap {
  GRect bounds;
  uint8_t* data;
} GBitmap;

typedef struct GBitmapDataRowInfo {
  uint8_t* data;
  int16_t min_x;
  int16_t max_x;
} GBitmapDataRowInfo;

#define GRect(x, y, w, h) ((GRect){{(x), (y)}, {(w), (h)}})
#define GPoint(x, y) ((GPoint){(x), (y)})

typedef uint32_t GColor;
#define gcolor_equal(a, b) ((a) == (b))
// ARGB8 bytes as the SDK defines them (2 bits per channel under the alpha
// pair), so contrast can be computed from the constants.
#define GColorClear 0
#define GColorBlack 0xC0
#define GColorWhite 0xFF
#define GColorChromeYellow 0xF8
#define GColorMintGreen 0xEE
#define GColorPastelYellow 0xFE
#define GColorSunsetOrange 0xF5
#define GColorDarkGray 0xD5
#define GColorLightGray 0xEA
#define GColorOrange 0xF4
#define GColorRed 0xF0
#define GColorIslamicGreen 0xC8
#define GColorBlue 0xC3
#define GColorKellyGreen 0xD8
#define GColorGreen 0xCC
#define GColorYellow 0xFC
#define GColorLimerick 0xE8
#define GColorDukeBlue 0xC2
#define GColorOxfordBlue 0xC1
#define GColorTiffanyBlue 0xCA
#define GColorElectricBlue 0xDF
#define GColorScreaminGreen 0xDD
#define GColorWindsorTan 0xE4
#define GColorRajah 0xF9
#define GColorIcterine 0xFD
#define GColorDarkCandyAppleRed 0xE0
#define GColorCyan 0xCF
#define GColorMelon 0xFA
#define GColorBulgarianRose 0xD0
static inline GColor GColorFromRGB(int r, int g, int b) {
  (void)r;
  (void)g;
  (void)b;
  return (GColor)0;
}

typedef enum { GCornerNone = 0 } GCornerMask;

typedef enum {
  GTextOverflowModeWordWrap,
  GTextOverflowModeTrailingEllipsis,
  GTextOverflowModeFill
} GTextOverflowMode;

typedef enum { GTextAlignmentLeft, GTextAlignmentCenter, GTextAlignmentRight } GTextAlignment;

typedef const void* GFont;
typedef void* ResHandle;
// Opaque; the SDK version exposes text-attribute fields the face never uses.
typedef struct GTextAttributes GTextAttributes;
typedef int32_t HealthValue;

#define FONT_KEY_GOTHIC_14_BOLD "FONT_KEY_GOTHIC_14_BOLD"
#define FONT_KEY_GOTHIC_18_BOLD "FONT_KEY_GOTHIC_18_BOLD"
#define FONT_KEY_ROBOTO_BOLD_SUBSET_49 "FONT_KEY_ROBOTO_BOLD_SUBSET_49"
#define FONT_KEY_LECO_60_NUMBERS_AM_PM "font"
#define RESOURCE_ID_FONT_VGA_16 1
#define RESOURCE_ID_FONT_VGA_64 2

typedef enum {
  APP_MSG_OK = 0,
  APP_MSG_SEND_TIMEOUT,
  APP_MSG_SEND_REJECTED,
  APP_MSG_NOT_CONNECTED,
  APP_MSG_APP_NOT_RUNNING,
  APP_MSG_INVALID_ARGS,
  APP_MSG_BUSY,
  APP_MSG_BUFFER_OVERFLOW,
  APP_MSG_ALREADY_RELEASED,
  APP_MSG_CALLBACK_ALREADY_REGISTERED,
  APP_MSG_CALLBACK_NOT_REGISTERED,
  APP_MSG_OUT_OF_MEMORY,
  APP_MSG_CLOSED,
  APP_MSG_INTERNAL_ERROR,
  APP_MSG_INVALID_STATE,
} AppMessageResult;

typedef enum {
  TUPLE_BYTE_ARRAY = 0,
  TUPLE_CSTRING = 1,
  TUPLE_UINT = 2,
  TUPLE_INT = 3,
} TupleType;

typedef struct {
  uint32_t key;
  TupleType type;
  uint16_t length;
  union {
    uint8_t data[1];
    char cstring[1];
    uint32_t uint32;
    int32_t int32;
    uint16_t uint16;
    int16_t int16;
    uint8_t uint8;
    int8_t int8;
  } value[];
} Tuple;

typedef struct {
  uint8_t charge_percent;
  bool is_charging;
  bool is_plugged;
} BatteryChargeState;

typedef struct {
  void (*pebble_app_connection_handler)(bool connected);
  void (*pebblekit_connection_handler)(bool connected);
} ConnectionHandlers;

typedef uint32_t AnimationProgress;
typedef struct {
  void (*will_change)(GRect final_unobstructed_pixel_area, void* context);
  void (*change)(AnimationProgress progress, void* context);
  void (*did_change)(void* context);
} UnobstructedAreaHandlers;

typedef enum {
  HealthEventSignificantUpdate,
  HealthEventMovementUpdate,
  HealthEventSleepUpdate,
  HealthEventMetricAlert,
  HealthEventHeartRateUpdate
} HealthEventType;

typedef enum {
  HealthMetricStepCount,
  HealthMetricActiveSeconds,
  HealthMetricWalkedDistanceMeters,
  HealthMetricSleepSeconds,
  HealthMetricSleepRestfulSeconds,
  HealthMetricHeartRateBPM,
  HealthMetricHeartRateRawBPM
} HealthMetric;

typedef enum {
  HealthServiceAccessibilityMaskAvailable = 1 << 0,
  HealthServiceAccessibilityMaskNoPermission = 1 << 1,
  HealthServiceAccessibilityMaskNotSupported = 1 << 2
} HealthServiceAccessibilityMask;

typedef enum {
  HealthServiceTimeScopeOnce,
  HealthServiceTimeScopeDaily,
  HealthServiceTimeScopeWeekly
} HealthServiceTimeScope;

typedef enum {
  SECONDS_UNIT = 1 << 0,
  MINUTE_UNIT = 1 << 1,
  HOUR_UNIT = 1 << 2,
  DAY_UNIT = 1 << 3,
  MONTH_UNIT = 1 << 4,
  YEAR_UNIT = 1 << 5
} TimeUnits;

typedef struct {
  void (*load)(Window* window);
  void (*appear)(Window* window);
  void (*disappear)(Window* window);
  void (*unload)(Window* window);
} WindowHandlers;

#define APP_LOG_LEVEL_ERROR 1
#define APP_LOG_LEVEL_WARNING 2
#define APP_LOG_LEVEL_INFO 3
#define APP_LOG_LEVEL_DEBUG 4
#define APP_LOG_LEVEL_DEBUG_VERBOSE 5

#define SECONDS_PER_DAY 86400

// The real SDK generates these as extern uint32_t variables (assigned from the
// messageKeys list at build time), not #define constants. The mock matches that
// linkage so address-taking compiles here exactly as it does in the target build.
extern uint32_t MESSAGE_KEY_WEATHER_TEMP;
extern uint32_t MESSAGE_KEY_WEATHER_COND;
extern uint32_t MESSAGE_KEY_SETTINGS_THEME;
extern uint32_t MESSAGE_KEY_SETTINGS_NIGHT_THEME;
extern uint32_t MESSAGE_KEY_SETTINGS_UNITS;
extern uint32_t MESSAGE_KEY_SETTINGS_DATE_FORMAT;
extern uint32_t MESSAGE_KEY_WEATHER_HIGH;
extern uint32_t MESSAGE_KEY_WEATHER_LOW;
extern uint32_t MESSAGE_KEY_WEATHER_AQI;
extern uint32_t MESSAGE_KEY_WEATHER_UV;
extern uint32_t MESSAGE_KEY_SLOT_1;
extern uint32_t MESSAGE_KEY_SLOT_2;
extern uint32_t MESSAGE_KEY_SLOT_3;
extern uint32_t MESSAGE_KEY_SLOT_4;
extern uint32_t MESSAGE_KEY_SLOT_5;
extern uint32_t MESSAGE_KEY_SLOT_6;
extern uint32_t MESSAGE_KEY_SETTINGS_DOW_POSITION;
extern uint32_t MESSAGE_KEY_WEATHER_HUMIDITY;
extern uint32_t MESSAGE_KEY_WEATHER_PCP;
extern uint32_t MESSAGE_KEY_WEATHER_PRECIP_NOW;
extern uint32_t MESSAGE_KEY_WEATHER_LOW_TOMORROW;
extern uint32_t MESSAGE_KEY_WEATHER_TEMP_HIGH_TOMORROW;
extern uint32_t MESSAGE_KEY_WEATHER_HI_HOUR_TODAY;
extern uint32_t MESSAGE_KEY_WEATHER_LO_HOUR_TODAY;
extern uint32_t MESSAGE_KEY_WEATHER_HI_HOUR_TOMORROW;
extern uint32_t MESSAGE_KEY_WEATHER_LO_HOUR_TOMORROW;
extern uint32_t MESSAGE_KEY_SETTINGS_SHORT_DATE_FORMAT;
extern uint32_t MESSAGE_KEY_SETTINGS_WEATHER_WINDOW;
extern uint32_t MESSAGE_KEY_WEATHER_WIND_DIRECTION;
extern uint32_t MESSAGE_KEY_WEATHER_WIND_SPEED;
extern uint32_t MESSAGE_KEY_WEATHER_REQUEST;
extern uint32_t MESSAGE_KEY_WEATHER_WANT_AQI;
extern uint32_t MESSAGE_KEY_PLUGIN_INDEX;
extern uint32_t MESSAGE_KEY_PLUGIN_PROPERTY;
extern uint32_t MESSAGE_KEY_PLUGIN_TEXT;
extern uint32_t MESSAGE_KEY_PLUGIN_STATE;
extern uint32_t MESSAGE_KEY_PLUGIN_VALUE;
extern uint32_t MESSAGE_KEY_PLUGIN_MIN;
extern uint32_t MESSAGE_KEY_PLUGIN_MAX;
extern uint32_t MESSAGE_KEY_PLUGIN_UNIT;
extern uint32_t MESSAGE_KEY_PLUGIN_TIME;
extern uint32_t MESSAGE_KEY_PLUGIN_REQUEST;
extern uint32_t MESSAGE_KEY_SLOT_1_LABEL;
extern uint32_t MESSAGE_KEY_SLOT_2_LABEL;
extern uint32_t MESSAGE_KEY_SLOT_3_LABEL;
extern uint32_t MESSAGE_KEY_SLOT_4_LABEL;
extern uint32_t MESSAGE_KEY_SLOT_5_LABEL;
extern uint32_t MESSAGE_KEY_SLOT_6_LABEL;
extern uint32_t MESSAGE_KEY_SETTINGS_CRT_ABERRATION;
extern uint32_t MESSAGE_KEY_SETTINGS_CRT_CURVATURE;
extern uint32_t MESSAGE_KEY_SETTINGS_CRT_DEGAUSS;
extern uint32_t MESSAGE_KEY_SETTINGS_CHIME_VOLUME;
extern uint32_t MESSAGE_KEY_CHIME_TEST;
extern uint32_t MESSAGE_KEY_WEATHER_FETCHED_AT;
extern uint32_t MESSAGE_KEY_LONGITUDE;
extern uint32_t MESSAGE_KEY_LATITUDE;
extern uint32_t MESSAGE_KEY_SETTINGS_DEGAUSS_VOLUME;

// Handler typedefs and result types, spelled as the SDK umbrella header has
// them so prototypes below can match the SDK verbatim.
typedef void (*AppMessageInboxReceived)(DictionaryIterator* iterator, void* context);
typedef void (*AppMessageInboxDropped)(AppMessageResult reason, void* context);
typedef void (*AppMessageOutboxSent)(DictionaryIterator* iterator, void* context);
typedef void (*AppMessageOutboxFailed)(DictionaryIterator* iterator, AppMessageResult reason,
                                       void* context);
typedef void (*AppTimerCallback)(void* data);
typedef void (*BacklightHandler)(bool on);
typedef enum { ACCEL_AXIS_X = 0, ACCEL_AXIS_Y = 1, ACCEL_AXIS_Z = 2 } AccelAxisType;
typedef void (*AccelTapHandler)(AccelAxisType axis, int32_t direction);
// App Focus API surface used to silence the CRT strike while the face is
// covered. Spelled as the SDK umbrella header has it.
typedef void (*AppFocusHandler)(bool in_focus);
typedef struct {
  AppFocusHandler will_focus;
  AppFocusHandler did_focus;
} AppFocusHandlers;
// Speaker API surface used by the CRT strike sound and the hourly chime.
// Types stay child-sized: a note row and the waveforms the face picks among.
#define PACKED

typedef enum {
  SpeakerWaveformSine = 0,
  SpeakerWaveformSquare,
  SpeakerWaveformTriangle,
  SpeakerWaveformSawtooth,
} SpeakerWaveform;

typedef struct PACKED {
  uint8_t midi_note;
  uint8_t waveform;
  uint16_t duration_ms;
  uint8_t velocity;
  uint8_t reserved;
} SpeakerNote;

bool speaker_is_muted(void);

typedef enum {
  SpeakerPcmFormat_8kHz_8bit = 0,
  SpeakerPcmFormat_16kHz_8bit,
  SpeakerPcmFormat_8kHz_16bit,
  SpeakerPcmFormat_16kHz_16bit,
} SpeakerPcmFormat;

typedef struct {
  const void* data;
  uint32_t num_bytes;
  SpeakerPcmFormat format;
  uint8_t base_midi_note;
  bool loop;
} SpeakerSample;

typedef struct {
  const SpeakerNote* notes;
  uint32_t num_notes;
  const SpeakerSample* sample;
} SpeakerTrack;

bool speaker_play_tracks(const SpeakerTrack* tracks, uint32_t num_tracks, uint8_t volume);

typedef void (*BatteryStateHandler)(BatteryChargeState charge);
typedef void (*HealthEventHandler)(HealthEventType event, void* context);
typedef void (*TickHandler)(struct tm* tick_time, TimeUnits units_changed);
typedef void (*LayerUpdateProc)(struct Layer* layer, GContext* ctx);

typedef enum { DICT_OK = 0, DICT_NOT_ENOUGH_STORAGE, DICT_INVALID_ARGS } DictionaryResult;

typedef enum { S_SUCCESS = 0, E_ERROR = -1, E_DOES_NOT_EXIST = -9 } StatusCode;
typedef int32_t status_t;

// --- Function Prototypes ---
void app_event_loop(void);
AppMessageResult app_message_open(const uint32_t size_inbound, const uint32_t size_outbound);
AppMessageResult app_message_outbox_begin(DictionaryIterator** iterator);
AppMessageResult app_message_outbox_send(void);
AppMessageInboxDropped app_message_register_inbox_dropped(AppMessageInboxDropped dropped_callback);
AppMessageInboxReceived app_message_register_inbox_received(
    AppMessageInboxReceived received_callback);
AppMessageOutboxSent app_message_register_outbox_sent(AppMessageOutboxSent sent_callback);
AppMessageOutboxFailed app_message_register_outbox_failed(AppMessageOutboxFailed failed_callback);
AppTimer* app_timer_register(uint32_t timeout_ms, AppTimerCallback callback, void* callback_data);
void app_timer_cancel(AppTimer* timer);
void backlight_service_subscribe(BacklightHandler handler);
void backlight_service_unsubscribe(void);
void accel_tap_service_subscribe(AccelTapHandler handler);
void accel_tap_service_unsubscribe(void);
void app_focus_service_subscribe_handlers(AppFocusHandlers handlers);
void app_focus_service_unsubscribe(void);
GBitmap* graphics_capture_frame_buffer(GContext* ctx);
bool graphics_release_frame_buffer(GContext* ctx, GBitmap* buffer);
uint8_t* gbitmap_get_data(const GBitmap* bitmap);
GRect gbitmap_get_bounds(const GBitmap* bitmap);
GBitmapDataRowInfo gbitmap_get_data_row_info(const GBitmap* bitmap, uint16_t y);
uint16_t gbitmap_get_bytes_per_row(const GBitmap* bitmap);
BatteryChargeState battery_state_service_peek(void);
void battery_state_service_subscribe(BatteryStateHandler handler);
void battery_state_service_unsubscribe(void);
bool clock_is_24h_style(void);
bool connection_service_peek_pebble_app_connection(void);
void connection_service_subscribe(ConnectionHandlers handlers);
void connection_service_unsubscribe(void);
bool quiet_time_is_active(void);
Tuple* dict_find(const DictionaryIterator* iter, const uint32_t key);
DictionaryResult dict_write_uint8(DictionaryIterator* iter, const uint32_t key,
                                  const uint8_t value);
ResHandle resource_get_handle(uint32_t resource_id);
GFont fonts_load_custom_font(ResHandle handle);
void fonts_unload_custom_font(GFont font);
bool grect_equal(const GRect* const rect_a, const GRect* const rect_b);
void graphics_context_set_fill_color(GContext* ctx, GColor color);
void graphics_context_set_text_color(GContext* ctx, GColor color);
void graphics_draw_line(GContext* ctx, GPoint p0, GPoint p1);
void graphics_draw_text(GContext* ctx, const char* text, GFont const font, const GRect box,
                        const GTextOverflowMode overflow_mode, const GTextAlignment alignment,
                        GTextAttributes* text_attributes);
void graphics_fill_rect(GContext* ctx, GRect rect, uint16_t corner_radius, GCornerMask corner_mask);
bool health_service_events_subscribe(HealthEventHandler handler, void* context);
bool health_service_events_unsubscribe(void);
HealthServiceAccessibilityMask health_service_metric_accessible(HealthMetric metric,
                                                                time_t time_start, time_t time_end);
HealthValue health_service_peek_current_value(HealthMetric metric);
HealthValue health_service_sum_today(HealthMetric metric);
void layer_add_child(Layer* parent, Layer* child);
Layer* layer_create(GRect frame);
void layer_destroy(Layer* layer);
GRect layer_get_bounds(const Layer* layer);
GRect layer_get_unobstructed_bounds(const Layer* layer);
void layer_mark_dirty(Layer* layer);
void layer_set_update_proc(Layer* layer, LayerUpdateProc update_proc);
bool persist_exists(const uint32_t key);
int32_t persist_read_int(const uint32_t key);
status_t persist_write_int(const uint32_t key, const int32_t value);
status_t persist_delete(const uint32_t key);
int persist_write_string(const uint32_t key, const char* cstring);
int persist_read_string(const uint32_t key, char* buffer, const size_t buffer_size);
int persist_write_data(const uint32_t key, const void* data, const size_t size);
int persist_read_data(const uint32_t key, void* buffer, const size_t buffer_size);
int persist_get_size(const uint32_t key);
// Test helpers/knobs below are not part of the real SDK
void mock_persist_reset(void);
void mock_reset(void);
extern int mock_persist_write_count;
extern int32_t mock_heart_rate;
extern int mock_health_accessible_count;
extern int mock_health_sum_today_count;
extern int mock_health_peek_count;
// Per-metric permission knob, indexed by HealthMetric; a value without the
// Available bit routes update_health_info() down its sentinel branch.
#define MOCK_HEALTH_METRIC_COUNT 7
extern HealthServiceAccessibilityMask mock_health_accessible[MOCK_HEALTH_METRIC_COUNT];
// Per-metric sum values, indexed by HealthMetric; distinct power-on defaults
// (pebble_mock.c) so wrong-metric wiring shows a tell-tale, not a plausible
// reading. mock_heart_rate plays the same role for instant reads.
extern int32_t mock_health_sum_today_value[MOCK_HEALTH_METRIC_COUNT];
extern time_t mock_time_offset;
extern bool mock_quiet_time_active;
extern uint8_t mock_battery_percent;
extern bool mock_battery_charging;
extern bool mock_bt_connected;
extern bool mock_clock_24h;
extern bool mock_outbox_begin_ok;
// app_message_open: the result it returns, and the sizes it was last given.
extern AppMessageResult mock_app_message_open_result;
extern uint32_t mock_app_message_open_inbound;
extern uint32_t mock_app_message_open_outbound;
// APP_LOG capture: the last formatted line and how many were logged.
extern int mock_log_count;
extern char mock_last_log[128];
// How many times speaker_is_muted() was asked.
extern int mock_speaker_muted_query_count;
extern int mock_speaker_tone_count;
extern uint16_t mock_speaker_tone_freq_hz;
extern uint32_t mock_speaker_tone_duration_ms;
extern uint8_t mock_speaker_tone_volume;
extern SpeakerWaveform mock_speaker_tone_waveform;
extern int mock_outbox_sends;
extern int mock_mark_dirty_count;
// Subscription recording: init()'s wiring is asserted, not assumed.
extern int mock_tick_subscribe_count;
extern TimeUnits mock_tick_units;
extern int mock_battery_subscribe_count;
extern int mock_connection_subscribe_count;
extern int mock_health_subscribe_count;
extern int mock_unobstructed_subscribe_count;
// Unsubscribe recording: deinit() must release everything init() took.
extern int mock_tick_unsubscribe_count;
extern int mock_battery_unsubscribe_count;
extern int mock_connection_unsubscribe_count;
extern int mock_health_unsubscribe_count;
extern int mock_unobstructed_unsubscribe_count;
extern int mock_app_focus_unsubscribe_count;
extern int mock_backlight_subscribe_count;
extern int mock_backlight_unsubscribe_count;
// The last handler registered; tests drive backlight transitions through it.
extern BacklightHandler mock_backlight_handler;
extern int mock_accel_tap_subscribe_count;
extern int mock_accel_tap_unsubscribe_count;
extern AccelTapHandler mock_accel_tap_handler;
// The last focus handlers registered; tests drive coverage changes through
// mock_app_focus_handlers.did_focus.
extern AppFocusHandlers mock_app_focus_handlers;
// app_timer_register records its last call so tests can fire a delayed
// callback manually: invoke mock_timer_callback(NULL) and assert the timeout,
// or fire one handle with mock_timer_fire (which also marks it dead).
// layer_destroy records each non-NULL destroy, in order, so unload tests can
// tell a real destroy from layer_destroy(NULL).
extern int mock_layer_destroy_count;
extern Layer* mock_layer_destroyed[8];
extern int mock_timer_register_count;
extern int mock_timer_cancel_count;
extern uint32_t mock_timer_last_ms;
extern AppTimerCallback mock_timer_callback;
void mock_timer_fire(AppTimer* timer);
// The mock screen: capture/_release wrap this buffer, tests stage into and
// assert out of it. GColor8 bytes, row-major, 200x228 like the glass.
extern uint8_t mock_framebuffer[200 * 228];
extern int mock_fb_capture_count;
extern int mock_fb_release_count;
extern int mock_window_set_bg_count;
extern GColor mock_window_first_bg;
extern bool mock_speaker_muted;
extern int mock_speaker_play_tracks_count;
extern uint32_t mock_speaker_last_num_tracks;
extern uint8_t mock_speaker_last_volume;
extern int mock_inbox_received_count;
extern int mock_inbox_dropped_count;
extern int mock_outbox_sent_count;
extern int mock_outbox_failed_count;
extern int mock_wordwrap_calls;
#define MOCK_MAX_FILL_RECTS 128
extern GRect mock_fill_rects[MOCK_MAX_FILL_RECTS];
extern GColor mock_fill_rect_colors[MOCK_MAX_FILL_RECTS];
extern int mock_fill_rect_count;
void mock_fill_rect_reset(void);

// Canvas text runs, recorded per draw_run with their active text color so
// tests can see accents (e.g. a `mark` unit run) the way mock_fill_rects
// lets them see bands.
#define MOCK_MAX_TEXT_RUNS 256
extern char mock_text_runs[MOCK_MAX_TEXT_RUNS][128];
extern GColor mock_text_run_colors[MOCK_MAX_TEXT_RUNS];
extern GRect mock_text_run_boxes[MOCK_MAX_TEXT_RUNS];
extern int mock_text_run_count;
void mock_text_runs_reset(void);
extern GRect mock_unobstructed_bounds;
void mock_dict_reset(void);
void mock_dict_add_int(uint32_t key, int32_t value);
void mock_dict_add_int_width(uint32_t key, int32_t value, uint16_t width);
void mock_dict_add_uint_width(uint32_t key, uint32_t value, uint16_t width);
void mock_dict_add_cstring(uint32_t key, const char* str);

// Outbound capture (writes between outbox_begin and outbox_send).
int mock_outbox_write_count(void);
bool mock_outbox_has(uint32_t key, uint8_t value);
bool speaker_is_muted(void);
bool speaker_play_tone(uint16_t frequency_hz, uint32_t duration_ms, uint8_t volume,
                       SpeakerWaveform waveform);
void tick_timer_service_subscribe(TimeUnits tick_units, TickHandler handler);
void tick_timer_service_unsubscribe(void);
void unobstructed_area_service_subscribe(UnobstructedAreaHandlers handlers, void* context);
void unobstructed_area_service_unsubscribe(void);
time_t time_start_of_today(void);
#define TRIG_MAX_ANGLE 0x10000
#define TRIG_MAX_RATIO 0xffff
int32_t sin_lookup(int32_t angle);
int32_t cos_lookup(int32_t angle);
Window* window_create(void);
void window_destroy(Window* window);
Layer* window_get_root_layer(const Window* window);
void window_set_background_color(Window* window, GColor background_color);
void window_set_window_handlers(Window* window, WindowHandlers handlers);
void window_stack_push(Window* window, bool animated);
void APP_LOG(uint8_t level, const char* fmt, ...);
