#include "pebble.h"
#include "unity.h"
#include <stdarg.h>

// Mock Data

// MESSAGE_KEY_* stand-ins, extern-linkage like the SDK's generated
// message_keys.auto.c (values are arbitrary but fixed so tests can key off
// them).
uint32_t MESSAGE_KEY_WEATHER_TEMP = 100;
uint32_t MESSAGE_KEY_WEATHER_COND = 101;
uint32_t MESSAGE_KEY_SETTINGS_THEME = 102;
uint32_t MESSAGE_KEY_SETTINGS_NIGHT_THEME = 144;
uint32_t MESSAGE_KEY_SETTINGS_UNITS = 103;
uint32_t MESSAGE_KEY_SETTINGS_DATE_FORMAT = 104;
uint32_t MESSAGE_KEY_WEATHER_HIGH = 107;
uint32_t MESSAGE_KEY_WEATHER_LOW = 108;
uint32_t MESSAGE_KEY_WEATHER_AQI = 109;
uint32_t MESSAGE_KEY_WEATHER_UV = 110;
uint32_t MESSAGE_KEY_SLOT_1 = 112;
uint32_t MESSAGE_KEY_SLOT_2 = 113;
uint32_t MESSAGE_KEY_SLOT_3 = 114;
uint32_t MESSAGE_KEY_SLOT_4 = 115;
uint32_t MESSAGE_KEY_SLOT_5 = 116;
uint32_t MESSAGE_KEY_SLOT_6 = 119;
uint32_t MESSAGE_KEY_SETTINGS_DOW_POSITION = 120;
uint32_t MESSAGE_KEY_WEATHER_HUMIDITY = 121;
uint32_t MESSAGE_KEY_WEATHER_PCP = 122;
uint32_t MESSAGE_KEY_WEATHER_PRECIP_NOW = 123;
uint32_t MESSAGE_KEY_WEATHER_LOW_TOMORROW = 124;
uint32_t MESSAGE_KEY_WEATHER_TEMP_HIGH_TOMORROW = 125;
uint32_t MESSAGE_KEY_WEATHER_HI_HOUR_TODAY = 126;
uint32_t MESSAGE_KEY_WEATHER_LO_HOUR_TODAY = 127;
uint32_t MESSAGE_KEY_WEATHER_HI_HOUR_TOMORROW = 128;
uint32_t MESSAGE_KEY_WEATHER_LO_HOUR_TOMORROW = 129;
uint32_t MESSAGE_KEY_SETTINGS_SHORT_DATE_FORMAT = 118;
uint32_t MESSAGE_KEY_SETTINGS_WEATHER_WINDOW = 134;
uint32_t MESSAGE_KEY_WEATHER_WIND_DIRECTION = 131;
uint32_t MESSAGE_KEY_WEATHER_WIND_SPEED = 132;
uint32_t MESSAGE_KEY_WEATHER_REQUEST = 133;
uint32_t MESSAGE_KEY_SETTINGS_CRT_ABERRATION = 135;
uint32_t MESSAGE_KEY_SETTINGS_CRT_CURVATURE = 136;
uint32_t MESSAGE_KEY_SETTINGS_CRT_DEGAUSS = 137;
uint32_t MESSAGE_KEY_SETTINGS_CHIME_VOLUME = 138;
uint32_t MESSAGE_KEY_CHIME_TEST = 139;
uint32_t MESSAGE_KEY_WEATHER_FETCHED_AT = 140;
uint32_t MESSAGE_KEY_LONGITUDE = 141;
uint32_t MESSAGE_KEY_LATITUDE = 142;
uint32_t MESSAGE_KEY_SETTINGS_DEGAUSS_VOLUME = 143;
uint32_t MESSAGE_KEY_WEATHER_WANT_AQI = 145;
uint32_t MESSAGE_KEY_PLUGIN_INDEX = 146;
uint32_t MESSAGE_KEY_PLUGIN_PROPERTY = 147;
uint32_t MESSAGE_KEY_PLUGIN_TEXT = 148;
uint32_t MESSAGE_KEY_PLUGIN_STATE = 149;
uint32_t MESSAGE_KEY_PLUGIN_VALUE = 150;
uint32_t MESSAGE_KEY_PLUGIN_MIN = 151;
uint32_t MESSAGE_KEY_PLUGIN_MAX = 152;
uint32_t MESSAGE_KEY_PLUGIN_UNIT = 153;
uint32_t MESSAGE_KEY_PLUGIN_TIME = 154;
uint32_t MESSAGE_KEY_SLOT_1_LABEL = 155;
uint32_t MESSAGE_KEY_SLOT_2_LABEL = 156;
uint32_t MESSAGE_KEY_SLOT_3_LABEL = 157;
uint32_t MESSAGE_KEY_SLOT_4_LABEL = 158;
uint32_t MESSAGE_KEY_SLOT_5_LABEL = 159;
uint32_t MESSAGE_KEY_SLOT_6_LABEL = 160;
uint32_t MESSAGE_KEY_PLUGIN_REQUEST = 161;

// Implementations
void app_event_loop(void) {}
AppMessageResult mock_app_message_open_result = APP_MSG_OK;
uint32_t mock_app_message_open_inbound = 0;
uint32_t mock_app_message_open_outbound = 0;
AppMessageResult app_message_open(const uint32_t size_inbound, const uint32_t size_outbound) {
  mock_app_message_open_inbound = size_inbound;
  mock_app_message_open_outbound = size_outbound;
  return mock_app_message_open_result;
}

bool mock_outbox_begin_ok = true;
int mock_outbox_sends = 0;
static void mock_outbox_capture_clear(void);
AppMessageResult app_message_outbox_begin(DictionaryIterator** iterator) {
  static int dummy;  // app code only checks the iterator for NULL
  mock_outbox_capture_clear();
  if (!mock_outbox_begin_ok) {
    *iterator = NULL;
    return APP_MSG_INVALID_STATE;
  }
  *iterator = (DictionaryIterator*)&dummy;
  return APP_MSG_OK;
}
AppMessageResult app_message_outbox_send(void) {
  mock_outbox_sends++;
  return APP_MSG_OK;
}
int mock_inbox_dropped_count = 0;
AppMessageInboxDropped app_message_register_inbox_dropped(AppMessageInboxDropped dropped_callback) {
  mock_inbox_dropped_count++;
  return dropped_callback;
}
int mock_inbox_received_count = 0;
AppMessageInboxReceived app_message_register_inbox_received(
    AppMessageInboxReceived received_callback) {
  mock_inbox_received_count++;
  return received_callback;
}
int mock_outbox_sent_count = 0;
AppMessageOutboxSent app_message_register_outbox_sent(AppMessageOutboxSent sent_callback) {
  mock_outbox_sent_count++;
  return sent_callback;
}
int mock_outbox_failed_count = 0;
AppMessageOutboxFailed app_message_register_outbox_failed(AppMessageOutboxFailed failed_callback) {
  mock_outbox_failed_count++;
  return failed_callback;
}

int mock_timer_register_count = 0;
int mock_timer_cancel_count = 0;
uint32_t mock_timer_last_ms = 0;
AppTimerCallback mock_timer_callback = NULL;
// Recorded, not scheduled: host tests fire delayed callbacks through
// mock_timer_fire(handle), or call mock_timer_callback (the last registered)
// with NULL. Handles are distinct and never NULL — callers that cancel an armed
// arm (crt.c's strike chain) must be observable. Cancelling a handle the mock
// did not hand out, or one already cancelled or fired, fails the test.
#define MOCK_MAX_TIMERS 32
static struct {
  AppTimerCallback callback;
  void* data;
  bool live;
} s_mock_timers[MOCK_MAX_TIMERS];
static int s_mock_timers_used = 0;
AppTimer* app_timer_register(uint32_t timeout_ms, AppTimerCallback callback, void* callback_data) {
  if (s_mock_timers_used >= MOCK_MAX_TIMERS) {
    TEST_FAIL_MESSAGE("mock timer table full; raise MOCK_MAX_TIMERS");
  }
  mock_timer_register_count++;
  mock_timer_last_ms = timeout_ms;
  mock_timer_callback = callback;
  s_mock_timers[s_mock_timers_used].callback = callback;
  s_mock_timers[s_mock_timers_used].data = callback_data;
  s_mock_timers[s_mock_timers_used].live = true;
  return &s_mock_timers[s_mock_timers_used++];
}
void app_timer_cancel(AppTimer* timer) {
  if (timer < (AppTimer*)s_mock_timers || timer >= (AppTimer*)&s_mock_timers[s_mock_timers_used]) {
    TEST_FAIL_MESSAGE("app_timer_cancel on a handle the mock never issued");
  }
  int i = (int)((char*)timer - (char*)s_mock_timers) / (int)sizeof(s_mock_timers[0]);
  if (!s_mock_timers[i].live) TEST_FAIL_MESSAGE("app_timer_cancel on a dead timer");
  s_mock_timers[i].live = false;
  mock_timer_cancel_count++;
}
void mock_timer_fire(AppTimer* timer) {
  int i = (int)((char*)timer - (char*)s_mock_timers) / (int)sizeof(s_mock_timers[0]);
  if (!s_mock_timers[i].live) TEST_FAIL_MESSAGE("mock_timer_fire on a dead timer");
  s_mock_timers[i].live = false;
  s_mock_timers[i].callback(s_mock_timers[i].data);
}

int mock_backlight_subscribe_count = 0;
int mock_backlight_unsubscribe_count = 0;
BacklightHandler mock_backlight_handler = NULL;
void backlight_service_subscribe(BacklightHandler handler) {
  mock_backlight_subscribe_count++;
  mock_backlight_handler = handler;
}
void backlight_service_unsubscribe(void) {
  mock_backlight_unsubscribe_count++;
  mock_backlight_handler = NULL;
}
int mock_accel_tap_subscribe_count = 0;
int mock_accel_tap_unsubscribe_count = 0;
AccelTapHandler mock_accel_tap_handler = NULL;
void accel_tap_service_subscribe(AccelTapHandler handler) {
  mock_accel_tap_subscribe_count++;
  mock_accel_tap_handler = handler;
}
void accel_tap_service_unsubscribe(void) {
  mock_accel_tap_unsubscribe_count++;
  mock_accel_tap_handler = NULL;
}
AppFocusHandlers mock_app_focus_handlers = {NULL, NULL};
void app_focus_service_subscribe_handlers(AppFocusHandlers handlers) {
  mock_app_focus_handlers = handlers;
}
int mock_app_focus_unsubscribe_count = 0;
void app_focus_service_unsubscribe(void) {
  mock_app_focus_unsubscribe_count++;
  mock_app_focus_handlers = (AppFocusHandlers){NULL, NULL};
}

uint8_t mock_framebuffer[200 * 228];
int mock_fb_capture_count = 0;
int mock_fb_release_count = 0;
static GBitmap s_mock_fb = {GRect(0, 0, 200, 228), mock_framebuffer};
GBitmap* graphics_capture_frame_buffer(GContext* ctx) {
  (void)ctx;
  mock_fb_capture_count++;
  return &s_mock_fb;
}
bool graphics_release_frame_buffer(GContext* ctx, GBitmap* buffer) {
  (void)ctx;
  mock_fb_release_count++;
  return buffer == &s_mock_fb;
}
uint8_t* gbitmap_get_data(const GBitmap* bitmap) {
  return bitmap->data;
}
GRect gbitmap_get_bounds(const GBitmap* bitmap) {
  return bitmap->bounds;
}
GBitmapDataRowInfo gbitmap_get_data_row_info(const GBitmap* bitmap, uint16_t y) {
  GBitmapDataRowInfo info = {
      .data = bitmap->data + y * PBL_DISPLAY_WIDTH, .min_x = 0, .max_x = PBL_DISPLAY_WIDTH - 1};
  return info;
}
uint16_t gbitmap_get_bytes_per_row(const GBitmap* bitmap) {
  (void)bitmap;
  return PBL_DISPLAY_WIDTH;
}

bool mock_speaker_muted = false;
int mock_speaker_play_tracks_count = 0;
uint32_t mock_speaker_last_num_tracks = 0;
uint8_t mock_speaker_last_volume = 0;
bool speaker_play_tracks(const SpeakerTrack* tracks, uint32_t num_tracks, uint8_t volume) {
  (void)tracks;
  mock_speaker_play_tracks_count++;
  mock_speaker_last_num_tracks = num_tracks;
  mock_speaker_last_volume = volume;
  return true;
}
int mock_speaker_muted_query_count = 0;
bool speaker_is_muted(void) {
  mock_speaker_muted_query_count++;
  return mock_speaker_muted;
}

uint8_t mock_battery_percent = 100;
bool mock_battery_charging = false;
BatteryChargeState battery_state_service_peek(void) {
  BatteryChargeState state = {.charge_percent = mock_battery_percent,
                              .is_charging = mock_battery_charging};
  return state;
}

int mock_battery_subscribe_count = 0;
void battery_state_service_subscribe(BatteryStateHandler handler) {
  (void)handler;
  mock_battery_subscribe_count++;
}
int mock_battery_unsubscribe_count = 0;
void battery_state_service_unsubscribe(void) {
  mock_battery_unsubscribe_count++;
}
bool mock_clock_24h = false;
bool clock_is_24h_style(void) {
  return mock_clock_24h;
}
bool mock_bt_connected = true;
bool connection_service_peek_pebble_app_connection(void) {
  return mock_bt_connected;
}
bool mock_quiet_time_active = false;
bool quiet_time_is_active(void) {
  return mock_quiet_time_active;
}
int mock_connection_subscribe_count = 0;
void connection_service_subscribe(ConnectionHandlers handlers) {
  (void)handlers;
  mock_connection_subscribe_count++;
}
int mock_connection_unsubscribe_count = 0;
void connection_service_unsubscribe(void) {
  mock_connection_unsubscribe_count++;
}

// Scriptable inbound dictionary: tests stage tuples with mock_dict_add_*()
// and dict_find() serves them back, so inbox_received_callback is testable.
// Capacity covers the real weather payload (weather.js WEATHER_FIELDS) with
// headroom, so tests can stage the message shape the watch actually gets.
#define MOCK_DICT_MAX 24
#define MOCK_DICT_TUPLE_BYTES 64
static uint8_t mock_dict_storage[MOCK_DICT_MAX][MOCK_DICT_TUPLE_BYTES];
static int mock_dict_count = 0;

void mock_dict_reset(void) {
  mock_dict_count = 0;
}

static Tuple* mock_dict_new_slot(uint32_t key, uint16_t width, TupleType type) {
  if (mock_dict_count >= MOCK_DICT_MAX) {
    TEST_FAIL_MESSAGE("mock dict capacity exceeded; raise MOCK_DICT_MAX");
  }
  if (width >= MOCK_DICT_TUPLE_BYTES - sizeof(Tuple)) {
    TEST_FAIL_MESSAGE("mock dict tuple too wide; raise MOCK_DICT_TUPLE_BYTES");
  }
  Tuple* t = (Tuple*)mock_dict_storage[mock_dict_count++];
  t->key = key;
  t->type = type;
  t->length = width;
  return t;
}

void mock_dict_add_int(uint32_t key, int32_t value) {
  mock_dict_add_int_width(key, value, 4);
}

// Staging for tuple_get_int's wire-width arms: the SDK sends 1-, 2- or 4-byte
// ints; the mock has to be able to stage them all.
void mock_dict_add_int_width(uint32_t key, int32_t value, uint16_t width) {
  Tuple* t = mock_dict_new_slot(key, width, TUPLE_INT);
  if (width == 1) {
    t->value->uint8 = (uint8_t)value;
  } else if (width == 2) {
    t->value->uint16 = (uint16_t)value;
  } else {
    t->value->int32 = value;
  }
}

void mock_dict_add_uint_width(uint32_t key, uint32_t value, uint16_t width) {
  Tuple* t = mock_dict_new_slot(key, width, TUPLE_UINT);
  if (width == 1) {
    t->value->uint8 = (uint8_t)value;
  } else if (width == 2) {
    t->value->uint16 = (uint16_t)value;
  } else {
    t->value->uint32 = value;
  }
}

void mock_dict_add_cstring(uint32_t key, const char* str) {
  size_t len = strlen(str) + 1;
  Tuple* t = mock_dict_new_slot(key, (uint16_t)len, TUPLE_CSTRING);
  strcpy(t->value->cstring, str);
}

Tuple* dict_find(const DictionaryIterator* iter, uint32_t key) {
  (void)iter;
  for (int i = 0; i < mock_dict_count; i++) {
    Tuple* t = (Tuple*)mock_dict_storage[i];
    if (t->key == key) return t;
  }
  return NULL;
}
// Outbound capture of the message being built: each outbox_begin starts a
// fresh dictionary, like the SDK's. The only outbox payload is the weather
// request, whose keys are its contract — tests must see them, not just count
// sends. Assertions go through the accessors, not this storage.
#define MOCK_OUTBOX_WRITES_MAX 8
static struct {
  uint32_t key;
  uint8_t value;
} s_mock_outbox_writes[MOCK_OUTBOX_WRITES_MAX];
static int s_mock_outbox_write_count = 0;

static void mock_outbox_capture_clear(void) {
  s_mock_outbox_write_count = 0;
}

int mock_outbox_write_count(void) {
  return s_mock_outbox_write_count;
}

bool mock_outbox_has(uint32_t key, uint8_t value) {
  for (int i = 0; i < s_mock_outbox_write_count; i++) {
    if (s_mock_outbox_writes[i].key == key && s_mock_outbox_writes[i].value == value) return true;
  }
  return false;
}

DictionaryResult dict_write_uint8(DictionaryIterator* iter, const uint32_t key,
                                  const uint8_t value) {
  (void)iter;
  if (s_mock_outbox_write_count >= MOCK_OUTBOX_WRITES_MAX) {
    TEST_FAIL_MESSAGE("mock outbox capture full; raise MOCK_OUTBOX_WRITES_MAX");
  }
  s_mock_outbox_writes[s_mock_outbox_write_count].key = key;
  s_mock_outbox_writes[s_mock_outbox_write_count].value = value;
  s_mock_outbox_write_count++;
  return DICT_OK;
}

ResHandle resource_get_handle(uint32_t resource_id) {
  return (ResHandle)(uintptr_t)resource_id;
}

// Stable one-to-one with the handle, like the SDK's font cache, so tests can
// tell the two baked sizes apart.
GFont fonts_load_custom_font(ResHandle handle) {
  static char s_mock_fonts[8];
  return (GFont)&s_mock_fonts[(uintptr_t)handle % 8];
}

void fonts_unload_custom_font(GFont font) {
  (void)font;
}

bool grect_equal(const GRect* const rect_a, const GRect* const rect_b) {
  return rect_a->origin.x == rect_b->origin.x && rect_a->origin.y == rect_b->origin.y &&
         rect_a->size.w == rect_b->size.w && rect_a->size.h == rect_b->size.h;
}

static GColor s_mock_fill_color = GColorClear;
void graphics_context_set_fill_color(GContext* ctx, GColor color) {
  (void)ctx;
  s_mock_fill_color = color;
}
static GColor s_mock_text_color = GColorClear;
void graphics_context_set_text_color(GContext* ctx, GColor color) {
  (void)ctx;
  s_mock_text_color = color;
}
void graphics_draw_line(GContext* ctx, GPoint p0, GPoint p1) {
  (void)ctx;
  (void)p0;
  (void)p1;
}
int mock_wordwrap_calls = 0;
char mock_text_runs[MOCK_MAX_TEXT_RUNS][128];
GColor mock_text_run_colors[MOCK_MAX_TEXT_RUNS];
GRect mock_text_run_boxes[MOCK_MAX_TEXT_RUNS];
int mock_text_run_count = 0;
void mock_text_runs_reset(void) {
  mock_text_run_count = 0;
}
void graphics_draw_text(GContext* ctx, const char* text, GFont const font, const GRect box,
                        const GTextOverflowMode overflow_mode, const GTextAlignment alignment,
                        GTextAttributes* text_attributes) {
  (void)ctx;
  (void)font;
  (void)alignment;
  (void)text_attributes;
  if (overflow_mode == GTextOverflowModeWordWrap) mock_wordwrap_calls++;
  if (mock_text_run_count >= MOCK_MAX_TEXT_RUNS) {
    TEST_FAIL_MESSAGE("mock text recorder full; raise MOCK_MAX_TEXT_RUNS");
  }
  if (strlen(text) >= sizeof(mock_text_runs[0])) {
    TEST_FAIL_MESSAGE("mock text run truncated; widen mock_text_runs");
  }
  snprintf(mock_text_runs[mock_text_run_count], sizeof(mock_text_runs[0]), "%s", text);
  mock_text_run_colors[mock_text_run_count] = s_mock_text_color;
  mock_text_run_boxes[mock_text_run_count] = box;
  mock_text_run_count++;
}
GRect mock_fill_rects[MOCK_MAX_FILL_RECTS];
GColor mock_fill_rect_colors[MOCK_MAX_FILL_RECTS];
int mock_fill_rect_count = 0;
void mock_fill_rect_reset(void) {
  mock_fill_rect_count = 0;
}
void graphics_fill_rect(GContext* ctx, GRect rect, uint16_t corner_radius,
                        GCornerMask corner_mask) {
  (void)ctx;
  (void)corner_radius;
  (void)corner_mask;
  if (mock_fill_rect_count >= MOCK_MAX_FILL_RECTS) {
    TEST_FAIL_MESSAGE("mock fill recorder full; raise MOCK_MAX_FILL_RECTS");
  }
  mock_fill_rects[mock_fill_rect_count] = rect;
  mock_fill_rect_colors[mock_fill_rect_count++] = s_mock_fill_color;
}

int mock_health_subscribe_count = 0;
bool health_service_events_subscribe(HealthEventHandler handler, void* context) {
  (void)handler;
  (void)context;
  mock_health_subscribe_count++;
  return true;
}
int mock_health_unsubscribe_count = 0;
bool health_service_events_unsubscribe(void) {
  mock_health_unsubscribe_count++;
  return true;
}
int32_t mock_heart_rate = 0;
int mock_health_accessible_count = 0;
int mock_health_sum_today_count = 0;
int mock_health_peek_count = 0;
// Per-metric permission, indexed by HealthMetric; default Available.
HealthServiceAccessibilityMask mock_health_accessible[MOCK_HEALTH_METRIC_COUNT];

HealthServiceAccessibilityMask health_service_metric_accessible(HealthMetric metric,
                                                                time_t time_start,
                                                                time_t time_end) {
  mock_health_accessible_count++;
  // An explicit denial wins over every other rule.
  if (mock_health_accessible[metric] != HealthServiceAccessibilityMaskAvailable) {
    return mock_health_accessible[metric];
  }
  // Mirror real firmware: heart-rate accessibility is only reported for an
  // instant query; a time-range query comes back unsupported.
  if (metric == HealthMetricHeartRateBPM && time_start != time_end) {
    return HealthServiceAccessibilityMaskNotSupported;
  }
  return HealthServiceAccessibilityMaskAvailable;
}
HealthValue health_service_peek_current_value(HealthMetric metric) {
  mock_health_peek_count++;
  if (metric == HealthMetricHeartRateBPM) return mock_heart_rate;
  return 0;
}
// Per-metric sum values, indexed by HealthMetric — distinct defaults, so a
// formatter wired to the wrong metric shows a tell-tale number instead of a
// plausible one.
int32_t mock_health_sum_today_value[MOCK_HEALTH_METRIC_COUNT];

// Power-on defaults; mock_reset restores these. HR rows are 0: HR is an
// instant read (mock_heart_rate), never summed.
static void mock_health_values_reset(void) {
  static const int32_t defaults[MOCK_HEALTH_METRIC_COUNT] = {
      5678,   // StepCount
      2700,   // ActiveSeconds (-> 45 display minutes)
      4321,   // WalkedDistanceMeters
      26100,  // SleepSeconds (7h 15m)
      19000,  // SleepRestfulSeconds
      0,      // HeartRateBPM
      0,      // HeartRateRawBPM
  };
  for (int i = 0; i < MOCK_HEALTH_METRIC_COUNT; i++) {
    mock_health_sum_today_value[i] = defaults[i];
  }
}

HealthValue health_service_sum_today(HealthMetric metric) {
  mock_health_sum_today_count++;
  return mock_health_sum_today_value[metric];
}

void layer_add_child(Layer* parent, Layer* child) {
  (void)parent;
  (void)child;
}
// Return sentinels instead of NULL so layer-attached code paths are testable.
static char mock_layer_storage[8];
static int mock_layers_given = 0;
Layer* layer_create(GRect frame) {
  (void)frame;
  return (Layer*)&mock_layer_storage[mock_layers_given++ % 8];
}
int mock_layer_destroy_count = 0;
Layer* mock_layer_destroyed[8];
void layer_destroy(Layer* layer) {
  if (!layer) return;
  if (mock_layer_destroy_count < 8) mock_layer_destroyed[mock_layer_destroy_count] = layer;
  mock_layer_destroy_count++;
}
GRect layer_get_bounds(const Layer* layer) {
  (void)layer;
  // The face targets emery, so the root layer spans the 200x228 screen.
  return GRect(0, 0, 200, 228);
}
// Tests shrink this from the bottom to stand in for a Quick View overlay.
GRect mock_unobstructed_bounds = GRect(0, 0, 200, 228);
GRect layer_get_unobstructed_bounds(const Layer* layer) {
  (void)layer;
  return mock_unobstructed_bounds;
}
int mock_mark_dirty_count = 0;
void layer_mark_dirty(Layer* layer) {
  (void)layer;
  mock_mark_dirty_count++;
}
void layer_set_update_proc(Layer* layer, LayerUpdateProc update_proc) {
  (void)layer;
  (void)update_proc;
}

// Key-exact store: persist keys are sparse (1000-1032 today), so an indexed
// array would need a modulus — and silently alias keys a multiple of it
// apart (test_mock_persist_should_keep_distant_keys_independent pins the
// bug class). Capacity overflow fails loud, like the dict/outbox mocks.
#define MOCK_PERSIST_MAX_KEYS 64
static struct {
  uint32_t key;
  int32_t value;
  uint8_t data[128];  // strings and data records
  int size;
} s_mock_persist[MOCK_PERSIST_MAX_KEYS];
static int s_mock_persist_count = 0;

static int mock_persist_slot(uint32_t key) {
  for (int i = 0; i < s_mock_persist_count; i++) {
    if (s_mock_persist[i].key == key) return i;
  }
  return -1;
}

int mock_persist_write_count = 0;

bool persist_exists(const uint32_t key) {
  return mock_persist_slot(key) >= 0;
}
int32_t persist_read_int(const uint32_t key) {
  int slot = mock_persist_slot(key);
  return slot >= 0 ? s_mock_persist[slot].value : 0;  // a missing key reads 0
}
static int mock_persist_slot_for_write(uint32_t key) {
  mock_persist_write_count++;
  int slot = mock_persist_slot(key);
  if (slot < 0) {
    if (s_mock_persist_count >= MOCK_PERSIST_MAX_KEYS) {
      TEST_FAIL_MESSAGE("mock persist capacity exceeded; raise MOCK_PERSIST_MAX_KEYS");
    }
    slot = s_mock_persist_count++;
    s_mock_persist[slot].key = key;
  }
  return slot;
}
status_t persist_write_int(const uint32_t key, const int32_t value) {
  s_mock_persist[mock_persist_slot_for_write(key)].value = value;
  return S_SUCCESS;
}
int persist_write_data(const uint32_t key, const void* data, const size_t size) {
  if (size > sizeof(s_mock_persist[0].data)) {
    TEST_FAIL_MESSAGE("mock persist record too long; raise its data size");
  }
  int slot = mock_persist_slot_for_write(key);
  memcpy(s_mock_persist[slot].data, data, size);
  s_mock_persist[slot].size = (int)size;
  return (int)size;
}
int persist_read_data(const uint32_t key, void* buffer, const size_t buffer_size) {
  int slot = mock_persist_slot(key);
  if (slot < 0) return E_DOES_NOT_EXIST;
  int size =
      s_mock_persist[slot].size < (int)buffer_size ? s_mock_persist[slot].size : (int)buffer_size;
  memcpy(buffer, s_mock_persist[slot].data, size);
  return size;
}
int persist_get_size(const uint32_t key) {
  int slot = mock_persist_slot(key);
  return slot < 0 ? E_DOES_NOT_EXIST : s_mock_persist[slot].size;
}
int persist_write_string(const uint32_t key, const char* cstring) {
  return persist_write_data(key, cstring, strlen(cstring) + 1);
}
int persist_read_string(const uint32_t key, char* buffer, const size_t buffer_size) {
  int slot = mock_persist_slot(key);
  if (slot < 0) return E_DOES_NOT_EXIST;
  snprintf(buffer, buffer_size, "%s", (const char*)s_mock_persist[slot].data);
  return (int)strlen(buffer) + 1;
}
status_t persist_delete(const uint32_t key) {
  int slot = mock_persist_slot(key);
  if (slot < 0) return E_ERROR;
  s_mock_persist[slot] = s_mock_persist[--s_mock_persist_count];
  return S_SUCCESS;
}
void mock_persist_reset(void) {
  s_mock_persist_count = 0;
}

int mock_tick_subscribe_count = 0;
TimeUnits mock_tick_units = 0;
void tick_timer_service_subscribe(TimeUnits tick_units, TickHandler handler) {
  (void)handler;
  mock_tick_subscribe_count++;
  mock_tick_units = tick_units;
}
int mock_tick_unsubscribe_count = 0;
void tick_timer_service_unsubscribe(void) {
  mock_tick_unsubscribe_count++;
}
int mock_unobstructed_subscribe_count = 0;
void unobstructed_area_service_subscribe(UnobstructedAreaHandlers handlers, void* context) {
  (void)handlers;
  (void)context;
  mock_unobstructed_subscribe_count++;
}
int mock_unobstructed_unsubscribe_count = 0;
void unobstructed_area_service_unsubscribe(void) {
  mock_unobstructed_unsubscribe_count++;
}
// Mock wall clock: starts at 2026-01-15 12:00:00 UTC and only moves when a test
// jumps this offset, so no run straddles a DST edge or an hour boundary and
// the health-event throttle needs no sleeping.
#define MOCK_EPOCH 1768478400
time_t mock_time_offset = 0;
time_t time(time_t* t) {
  time_t now = MOCK_EPOCH + mock_time_offset;
  if (t) *t = now;
  return now;
}
// Today's midnight on the mock clock, like the SDK — health range queries get
// a real day boundary instead of the epoch.
time_t time_start_of_today(void) {
  time_t now = time(NULL);
  struct tm* lt = localtime(&now);
  return now - (time_t)(lt->tm_hour * 3600 + lt->tm_min * 60 + lt->tm_sec);
}

// The SDK's trig tables, off a Taylor series (no libm, as on the watch).
int32_t sin_lookup(int32_t angle) {
  double turns =
      (double)(((angle % TRIG_MAX_ANGLE) + TRIG_MAX_ANGLE) % TRIG_MAX_ANGLE) / TRIG_MAX_ANGLE;
  if (turns > 0.75) {
    turns -= 1.0;
  } else if (turns > 0.25) {
    turns = 0.5 - turns;
  }
  double x = turns * 6.283185307179586;
  double x2 = x * x;
  double term = x;
  double sum = x;
  for (int n = 1; n <= 6; n++) {
    term *= -x2 / ((2 * n) * (2 * n + 1));
    sum += term;
  }
  return (int32_t)(sum * TRIG_MAX_RATIO + (sum < 0 ? -0.5 : 0.5));
}
int32_t cos_lookup(int32_t angle) {
  return sin_lookup(angle + TRIG_MAX_ANGLE / 4);
}

int mock_speaker_tone_count = 0;
uint16_t mock_speaker_tone_freq_hz = 0;
uint32_t mock_speaker_tone_duration_ms = 0;
uint8_t mock_speaker_tone_volume = 0;
SpeakerWaveform mock_speaker_tone_waveform = SpeakerWaveformSine;
bool speaker_play_tone(uint16_t frequency_hz, uint32_t duration_ms, uint8_t volume,
                       SpeakerWaveform waveform) {
  mock_speaker_tone_count++;
  mock_speaker_tone_freq_hz = frequency_hz;
  mock_speaker_tone_duration_ms = duration_ms;
  mock_speaker_tone_volume = volume;
  mock_speaker_tone_waveform = waveform;
  return true;
}

Window* window_create(void) {
  return NULL;
}
void window_destroy(Window* window) {
  (void)window;
}
Layer* window_get_root_layer(const Window* window) {
  (void)window;
  return NULL;
}
int mock_window_set_bg_count = 0;
GColor mock_window_first_bg;
void window_set_background_color(Window* window, GColor background_color) {
  (void)window;
  if (mock_window_set_bg_count == 0) mock_window_first_bg = background_color;
  mock_window_set_bg_count++;
}
void window_set_window_handlers(Window* window, WindowHandlers handlers) {
  (void)window;
  (void)handlers;
}
void window_stack_push(Window* window, bool animated) {
  (void)window;
  (void)animated;
}

int mock_log_count = 0;
char mock_last_log[128] = "";
void APP_LOG(uint8_t level, const char* fmt, ...) {
  (void)level;
  va_list args;
  va_start(args, fmt);
  vsnprintf(mock_last_log, sizeof(mock_last_log), fmt, args);
  va_end(args);
  mock_log_count++;
  printf("%s\n", mock_last_log);
}

// All knobs and counters back to their power-on values. setUp calls this via
// reset_all_state(); new mock state belongs here.
void mock_reset(void) {
  mock_time_offset = 0;
  mock_quiet_time_active = false;
  mock_battery_percent = 100;
  mock_battery_charging = false;
  mock_bt_connected = true;
  mock_clock_24h = false;
  mock_outbox_begin_ok = true;
  mock_app_message_open_result = APP_MSG_OK;
  mock_app_message_open_inbound = 0;
  mock_app_message_open_outbound = 0;
  mock_log_count = 0;
  mock_last_log[0] = '\0';
  mock_speaker_muted_query_count = 0;
  mock_tick_unsubscribe_count = 0;
  mock_battery_unsubscribe_count = 0;
  mock_connection_unsubscribe_count = 0;
  mock_health_unsubscribe_count = 0;
  mock_unobstructed_unsubscribe_count = 0;
  mock_app_focus_unsubscribe_count = 0;
  mock_outbox_sends = 0;
  s_mock_outbox_write_count = 0;
  mock_health_accessible_count = 0;
  for (int i = 0; i < MOCK_HEALTH_METRIC_COUNT; i++) {
    mock_health_accessible[i] = HealthServiceAccessibilityMaskAvailable;
  }
  mock_heart_rate = 0;

  mock_health_sum_today_count = 0;
  mock_health_peek_count = 0;
  mock_health_values_reset();
  mock_speaker_tone_count = 0;
  mock_speaker_tone_freq_hz = 0;
  mock_speaker_tone_duration_ms = 0;
  mock_speaker_tone_volume = 0;
  mock_speaker_tone_waveform = SpeakerWaveformSine;
  mock_mark_dirty_count = 0;
  mock_tick_subscribe_count = 0;
  mock_tick_units = 0;
  mock_battery_subscribe_count = 0;
  mock_connection_subscribe_count = 0;
  mock_backlight_subscribe_count = 0;
  mock_backlight_unsubscribe_count = 0;
  mock_backlight_handler = NULL;
  mock_accel_tap_subscribe_count = 0;
  mock_accel_tap_unsubscribe_count = 0;
  mock_accel_tap_handler = NULL;
  mock_app_focus_handlers = (AppFocusHandlers){NULL, NULL};
  mock_timer_register_count = 0;
  mock_timer_cancel_count = 0;
  mock_timer_last_ms = 0;
  mock_timer_callback = NULL;
  memset(s_mock_timers, 0, sizeof(s_mock_timers));
  s_mock_timers_used = 0;
  mock_fb_capture_count = 0;
  mock_fb_release_count = 0;
  mock_window_set_bg_count = 0;
  mock_speaker_muted = false;
  mock_speaker_play_tracks_count = 0;
  mock_speaker_last_num_tracks = 0;
  mock_speaker_last_volume = 0;
  memset(mock_framebuffer, 0xC0, sizeof(mock_framebuffer));  // opaque black glass
  mock_health_subscribe_count = 0;
  mock_unobstructed_subscribe_count = 0;
  mock_inbox_received_count = 0;
  mock_inbox_dropped_count = 0;
  mock_outbox_sent_count = 0;
  mock_outbox_failed_count = 0;
  mock_wordwrap_calls = 0;
  mock_persist_write_count = 0;
  mock_layers_given = 0;
  mock_layer_destroy_count = 0;
  mock_unobstructed_bounds = GRect(0, 0, 200, 228);
  s_mock_fill_color = GColorClear;
  s_mock_text_color = GColorClear;
  mock_dict_reset();
  mock_persist_reset();
  mock_text_runs_reset();
  mock_fill_rect_reset();
}
