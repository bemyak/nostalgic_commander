#pragma once
#include <pebble.h>

// Persistent storage keys. These are hand-assigned and deliberately
// independent of the auto-generated MESSAGE_KEY_* ids, so reordering the
// `messageKeys` array in package.json can never scramble saved data. Treat
// these numbers as a stable on-disk format: never reuse or renumber them.
#define PERSIST_KEY_WEATHER_TEMP 1000
// 1001 is retired (WEATHER_COND as a display string) — written to some
// watches already, never reused. The code form lives at
// PERSIST_KEY_WEATHER_COND_CODE.
#define PERSIST_KEY_WEATHER_AQI 1002
#define PERSIST_KEY_WEATHER_UV 1003
#define PERSIST_KEY_WEATHER_TIMESTAMP 1004
#define PERSIST_KEY_WEATHER_HUMIDITY 1005
#define PERSIST_KEY_WEATHER_PCP 1006
// 1007-1008 are retired (SUNRISE/SUNSET) — written to some watches already,
// never reused.
#define PERSIST_KEY_WEATHER_HIGH 1009
// 1010-1020 fall inside the settings block below; the weather cluster resumes
// after it.
#define PERSIST_KEY_WEATHER_LOW 1021
#define PERSIST_KEY_WEATHER_PRECIP_NOW 1022
#define PERSIST_KEY_WEATHER_LOW_TOMORROW 1023
#define PERSIST_KEY_WEATHER_HIGH_TOMORROW 1024
#define PERSIST_KEY_WEATHER_HI_HOUR_TODAY 1025
#define PERSIST_KEY_WEATHER_LO_HOUR_TODAY 1026
#define PERSIST_KEY_WEATHER_HI_HOUR_TOMORROW 1027
#define PERSIST_KEY_WEATHER_LO_HOUR_TOMORROW 1028
#define PERSIST_KEY_WEATHER_WIND_DIRECTION 1030
#define PERSIST_KEY_WEATHER_WIND_SPEED 1031
#define PERSIST_KEY_WEATHER_COND_CODE 1032

#define PERSIST_KEY_SETTINGS_THEME 1010
#define PERSIST_KEY_SETTINGS_UNITS 1011
#define PERSIST_KEY_SETTINGS_DATE_FORMAT 1012
#define PERSIST_KEY_SLOT_1 1013
#define PERSIST_KEY_SLOT_2 1014
#define PERSIST_KEY_SLOT_3 1015
#define PERSIST_KEY_SLOT_4 1016
#define PERSIST_KEY_SLOT_5 1017
#define PERSIST_KEY_SETTINGS_SHORT_DATE 1018
#define PERSIST_KEY_SLOT_6 1019
// 1029 is retired (SETTINGS_DISCONNECT_VIBE) — the OS owns phone-disconnect
// vibration now; written to some watches already, never reused.
#define PERSIST_KEY_SETTINGS_DOW 1020
#define PERSIST_KEY_SETTINGS_WEATHER_WINDOW 1033
// 1034-1036 are retired (CRT, CRT_SOUND, HOURLY_CHIME) — written to some
// watches already, never reused. load_settings() reads them once to migrate
// into the keys below, then deletes them.
#define PERSIST_KEY_LEGACY_CRT 1034
#define PERSIST_KEY_LEGACY_CRT_SOUND 1035
#define PERSIST_KEY_LEGACY_HOURLY_CHIME 1036
#define PERSIST_KEY_SETTINGS_CHIME_VOLUME 1037
#define PERSIST_KEY_LONGITUDE 1038
#define PERSIST_KEY_LATITUDE 1039
#define PERSIST_KEY_SETTINGS_CRT_ABERRATION 1040
#define PERSIST_KEY_SETTINGS_CRT_CURVATURE 1041
#define PERSIST_KEY_SETTINGS_CRT_DEGAUSS 1042
#define PERSIST_KEY_SETTINGS_DEGAUSS_VOLUME 1043
#define PERSIST_KEY_SETTINGS_NIGHT_THEME 1044
// Pebble complications: each list entry's last reading (a PluginReading), and
// each window's title.
#define PERSIST_KEY_PLUGIN_1 1045
#define PERSIST_KEY_PLUGIN_2 1046
#define PERSIST_KEY_PLUGIN_3 1047
#define PERSIST_KEY_PLUGIN_4 1048
#define PERSIST_KEY_PLUGIN_5 1049
#define PERSIST_KEY_SLOT_1_LABEL 1050
#define PERSIST_KEY_SLOT_2_LABEL 1051
#define PERSIST_KEY_SLOT_3_LABEL 1052
#define PERSIST_KEY_SLOT_4_LABEL 1053
#define PERSIST_KEY_SLOT_5_LABEL 1054
#define PERSIST_KEY_SLOT_6_LABEL 1055

// A reading older than this is refetched; it still shows until
// WEATHER_STALE_AGE_S.
#define WEATHER_CACHE_MAX_AGE_S (30 * 60)
// Weather older than this reads as no data.
#define WEATHER_STALE_AGE_S (2 * 60 * 60)
// A Pebble complication's reading unheard for this long reads as no data, as
// the weather does. The phone resends held readings well within it.
#define PLUGIN_STALE_AGE_S (2 * 60 * 60)
// The phone's resend runs on its own timers, which a sleeping phone can hold
// back. Past this age the watch asks for a fresh reading itself, every
// PLUGIN_REFRESH_GAP_S, so a reply can land before PLUGIN_STALE_AGE_S.
#define PLUGIN_REFRESH_AGE_S (105 * 60)
#define PLUGIN_REFRESH_GAP_S (10 * 60)
// How far ahead of the watch clock a payload's fetch time may claim to be.
#define WEATHER_STAMP_FUTURE_SLACK_S 60
// The weather fetch rides this minute edge of the hour clock.
#define WEATHER_FETCH_PERIOD_MIN 30
// A flapping link must not turn each reconnect into a request.
#define WEATHER_RECONNECT_MIN_GAP_S 60

// The settings page sends every setting in one message, the six window
// titles included: about 380 bytes at most.
#define APP_MESSAGE_INBOX_SIZE 512
// The weather request: a dictionary count byte plus four uint8 tuples of
// 7 header + 1 value bytes each = 33 bytes.
#define APP_MESSAGE_OUTBOX_SIZE 64

typedef enum {
  WEATHER_AGE_FRESH,         // every reading usable
  WEATHER_AGE_PREVIOUS_DAY,  // fetched on an earlier local day: the day-bound
                             // HI/LO readings no longer describe today
  WEATHER_AGE_STALE,         // no reading usable (too old, or no/impossible stamp)
} WeatherAge;

// Persists the weather readings under s_weather_stamp.
void save_weather_cache(void);
// Restores readings up to WEATHER_STALE_AGE_S old; false when a refetch is due
// (nothing usable stored, or older than WEATHER_CACHE_MAX_AGE_S).
bool load_weather_cache(void);
void load_settings(void);
void load_longitude(void);
void load_latitude(void);

// Pure decisions, kept apart from the state they steer.
WeatherAge weather_age(time_t stamp, time_t now);
// The time to stamp a payload with: the phone's fetch time when sane,
// otherwise `now`.
time_t weather_stamp_for(int32_t fetched_at, time_t now);
bool weather_fetch_due(int minute, bool needs_weather);
bool weather_fetch_after_settings(bool needs_weather, bool units_changed, bool window_changed,
                                  bool needed_weather, bool slots_changed);
// Whether a returning phone link should trigger a fetch: weather is shown
// and the held reading is older than the normal fetch cadence (or absent),
// unless the last reconnect-triggered request was under
// WEATHER_RECONNECT_MIN_GAP_S ago (`last_request` 0 = none yet).
bool weather_fetch_on_reconnect(bool needs_weather, time_t stamp, time_t now, time_t last_request);

// Applies weather_age() to the held readings.
void weather_expire(time_t now);
// Every weather reading back to its sentinel, and the cache marked unusable.
void weather_discard(void);
// Drops the Pebble complication readings older than PLUGIN_STALE_AGE_S.
void plugin_expire(time_t now);
// Whether a reading stamped `stamp` is due a refresh request (`last_request`
// 0 = none yet).
bool plugin_refresh_due(time_t stamp, time_t now, time_t last_request);
// Asks the phone for fresh readings when a shown one is due.
void request_plugins_if_due(time_t now);
// Whether the message the outbox just settled was that request; clears it.
bool plugin_request_settled(void);
// An entry's default title: its property's first word, PLUGIN_LABEL_CELLS
// letters, in capitals ("battery_level" gives BATT).
#define PLUGIN_LABEL_CELLS 4
void plugin_label_from(const char* property, char* label, size_t len);

// A fresh request; the retry budget starts over.
void request_weather(void);
// A retry-timer send; spends from the budget main.c counts.
void request_weather_retry(void);
int tuple_get_int(Tuple* tuple);
void inbox_received_callback(DictionaryIterator* iterator, void* context);
void inbox_dropped_callback(AppMessageResult reason, void* context);
