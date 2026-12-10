'use strict';

// The wire contract across the language boundary: the weather field table
// exists once in C (src/c/messaging.c, s_weather_fields) and once in JS
// (src/pkjs/weather.js, WEATHER_FIELDS), and package.json's messageKeys list the
// keys both halves speak. These tests parse the C side as text and demand equality, so a
// one-sided rename or sentinel drift fails here instead of surfacing as "--" on the wrist. The
// same scrape idiom pins the other cross-language seams: Clay's offered option ids and labels
// against the ComplicationDataSource enum, and the Clay shipped defaults against the C boots.

const {test} = require('node:test');
const assert = require('node:assert/strict');

const weather = require('../../src/pkjs/weather.js');
const config = require('../../src/pkjs/config.js');
const scrape = require('./contract-scrape.js');

const readRepoFile = scrape.readRepoFile;

// A sentinel cell is a literal or one of data.h's named weather sentinels.
function sentinelValue(cell) {
  if (/^-?\d+$/.test(cell)) return Number(cell);
  const def =
      readRepoFile('src/c/data.h').match(new RegExp('#define ' + cell + ' \\(?(-?\\d+)\\)?'));
  assert.ok(def, `${cell} is not defined in data.h`);
  return Number(def[1]);
}

// The rows of a MessageField table: {&MESSAGE_KEY_<NAME>, PERSIST_KEY_<NAME>,
// &target (or NULL for the slot table), <sentinel>[, wrapped across lines]}.
// Scoped to one table so identically-shaped rows elsewhere don't pollute it.
function parseCMessageRows(messagingC, arrayName) {
  const tableRe = new RegExp(arrayName + '\\[[^\\]]*\\]\\s*=\\s*\\{');
  const tableMatch = tableRe.exec(messagingC);
  assert.ok(tableMatch, `${arrayName} table not found in messaging.c`);
  const start = tableMatch.index;
  const table = messagingC.slice(start, messagingC.indexOf('};', start));
  const rowRe =
      /\{&MESSAGE_KEY_([A-Z0-9_]+),\s*(PERSIST_KEY_[A-Z0-9_]+),\s*(?:&[A-Za-z0-9_.]+|NULL),\s*(-?\d+|WEATHER_[A-Z_]+)\s*\}/g;
  const rows = new Map();
  let m;
  while ((m = rowRe.exec(table)) !== null) {
    assert.ok(!rows.has(m[1]), `duplicate C row for ${m[1]}`);
    rows.set(m[1], {persist: m[2], sentinel: sentinelValue(m[3])});
  }
  assert.ok(rows.size > 0, `${arrayName}: row regex matched nothing — pattern drift?`);
  return rows;
}

function cWeatherRows() { return parseCMessageRows(messagingC, 's_weather_fields'); }

// The message → persist pairing IS the on-disk format: a swapped PERSIST_KEY
// passes both per-side suites and corrupts the cache across versions. Written
// out, not derived: the exceptions (COND ↔ *_COND_CODE, *_TEMP_HIGH_TOMORROW
// ↔ *_HIGH_TOMORROW, *_SHORT_DATE_FORMAT ↔ *_SHORT_DATE, *_DOW_POSITION ↔
// *_DOW) are exactly the pairs name-mangling would get wrong.
const EXPECTED_PERSIST = new Map([
  ['WEATHER_TEMP', 'PERSIST_KEY_WEATHER_TEMP'],
  ['WEATHER_COND', 'PERSIST_KEY_WEATHER_COND_CODE'],
  ['WEATHER_AQI', 'PERSIST_KEY_WEATHER_AQI'],
  ['WEATHER_UV', 'PERSIST_KEY_WEATHER_UV'],
  ['WEATHER_HUMIDITY', 'PERSIST_KEY_WEATHER_HUMIDITY'],
  ['WEATHER_WIND_DIRECTION', 'PERSIST_KEY_WEATHER_WIND_DIRECTION'],
  ['WEATHER_WIND_SPEED', 'PERSIST_KEY_WEATHER_WIND_SPEED'],
  ['WEATHER_PCP', 'PERSIST_KEY_WEATHER_PCP'],
  ['WEATHER_PRECIP_NOW', 'PERSIST_KEY_WEATHER_PRECIP_NOW'],
  ['WEATHER_HIGH', 'PERSIST_KEY_WEATHER_HIGH'],
  ['WEATHER_LOW', 'PERSIST_KEY_WEATHER_LOW'],
  ['WEATHER_LOW_TOMORROW', 'PERSIST_KEY_WEATHER_LOW_TOMORROW'],
  ['WEATHER_TEMP_HIGH_TOMORROW', 'PERSIST_KEY_WEATHER_HIGH_TOMORROW'],
  ['WEATHER_HI_HOUR_TODAY', 'PERSIST_KEY_WEATHER_HI_HOUR_TODAY'],
  ['WEATHER_LO_HOUR_TODAY', 'PERSIST_KEY_WEATHER_LO_HOUR_TODAY'],
  ['WEATHER_HI_HOUR_TOMORROW', 'PERSIST_KEY_WEATHER_HI_HOUR_TOMORROW'],
  ['WEATHER_LO_HOUR_TOMORROW', 'PERSIST_KEY_WEATHER_LO_HOUR_TOMORROW'],
  ['WEATHER_FETCHED_AT', 'PERSIST_KEY_WEATHER_TIMESTAMP'],
  ['SETTINGS_THEME', 'PERSIST_KEY_SETTINGS_THEME'],
  ['SETTINGS_NIGHT_THEME', 'PERSIST_KEY_SETTINGS_NIGHT_THEME'],
  ['SETTINGS_UNITS', 'PERSIST_KEY_SETTINGS_UNITS'],
  ['SETTINGS_DATE_FORMAT', 'PERSIST_KEY_SETTINGS_DATE_FORMAT'],
  ['SETTINGS_SHORT_DATE_FORMAT', 'PERSIST_KEY_SETTINGS_SHORT_DATE'],
  ['SETTINGS_DOW_POSITION', 'PERSIST_KEY_SETTINGS_DOW'],
  ['SETTINGS_WEATHER_WINDOW', 'PERSIST_KEY_SETTINGS_WEATHER_WINDOW'],
  ['SETTINGS_CRT_ABERRATION', 'PERSIST_KEY_SETTINGS_CRT_ABERRATION'],
  ['SETTINGS_CRT_CURVATURE', 'PERSIST_KEY_SETTINGS_CRT_CURVATURE'],
  ['SETTINGS_CRT_DEGAUSS', 'PERSIST_KEY_SETTINGS_CRT_DEGAUSS'],
  ['SETTINGS_DEGAUSS_VOLUME', 'PERSIST_KEY_SETTINGS_DEGAUSS_VOLUME'],
  ['SETTINGS_CHIME_VOLUME', 'PERSIST_KEY_SETTINGS_CHIME_VOLUME'],
  ['SLOT_1', 'PERSIST_KEY_SLOT_1'],
  ['SLOT_2', 'PERSIST_KEY_SLOT_2'],
  ['SLOT_3', 'PERSIST_KEY_SLOT_3'],
  ['SLOT_4', 'PERSIST_KEY_SLOT_4'],
  ['SLOT_5', 'PERSIST_KEY_SLOT_5'],
  ['SLOT_6', 'PERSIST_KEY_SLOT_6'],
]);

const messagingC = readRepoFile('src/c/messaging.c');

test('C and JS weather tables carry identical keys and sentinels', () => {
  const c = cWeatherRows();
  const js = new Map(weather.WEATHER_FIELDS.map(f => [f.key, f.sentinel]));

  assert.deepEqual([...c.keys()].sort(), [...js.keys()].sort(), 'key sets differ');
  for (const [key, row] of c) {
    assert.equal(js.get(key), row.sentinel, `sentinel differs for ${key}`);
  }
});

test('every weather/settings/slot row persists under exactly the pinned key', () => {
  const all = new Map([
    ...parseCMessageRows(messagingC, 's_weather_fields'),
    ...parseCMessageRows(messagingC, 's_settings_fields'),
    ...parseCMessageRows(messagingC, 's_slot_keys'),
  ]);
  const actual = new Map([...all].map(([key, row]) => [key, row.persist]));
  assert.deepEqual(actual, EXPECTED_PERSIST);
});

test('the longitude rides its own message key, persisted outside the weather cache', () => {
  assert.ok(messagingC.includes('MESSAGE_KEY_LONGITUDE'), 'messaging.c never reads LONGITUDE');
  assert.ok(messagingC.includes('PERSIST_KEY_LONGITUDE'), 'messaging.c never persists it');
  assert.ok(JSON.parse(readRepoFile('package.json')).pebble.messageKeys.includes('LONGITUDE'));
  assert.match(readRepoFile('src/c/messaging.h'), /^#define PERSIST_KEY_LONGITUDE 1038$/m);
  assert.ok(
      !weather.WEATHER_FIELDS.some(f => f.key === 'LONGITUDE'), 'it must not expire as weather');
});

test('the latitude rides its own message key, persisted outside the weather cache', () => {
  assert.ok(messagingC.includes('MESSAGE_KEY_LATITUDE'), 'messaging.c never reads LATITUDE');
  assert.ok(messagingC.includes('PERSIST_KEY_LATITUDE'), 'messaging.c never persists it');
  assert.ok(JSON.parse(readRepoFile('package.json')).pebble.messageKeys.includes('LATITUDE'));
  assert.match(readRepoFile('src/c/messaging.h'), /^#define PERSIST_KEY_LATITUDE 1039$/m);
  assert.ok(
      !weather.WEATHER_FIELDS.some(f => f.key === 'LATITUDE'), 'it must not expire as weather');
});

test('persist values are unique and every pinned key is defined', () => {
  const header = readRepoFile('src/c/messaging.h');
  const defs = new Map();
  for (const m of header.matchAll(/^#define (PERSIST_KEY_[A-Z0-9_]+) (\d+)$/gm)) {
    assert.ok(!defs.has(m[1]), `duplicate define of ${m[1]}`);
    defs.set(m[1], Number(m[2]));
  }
  const values = [...defs.values()];
  assert.equal(new Set(values).size, values.length, 'PERSIST_KEY values must never collide');
  for (const name of EXPECTED_PERSIST.values()) {
    assert.ok(defs.has(name), `${name} is pinned but never defined`);
  }
});

test('the retired CRT, sound and chime switch keys stay reserved for the migration', () => {
  const header = readRepoFile('src/c/messaging.h');
  assert.match(header, /^#define PERSIST_KEY_LEGACY_CRT 1034$/m);
  assert.match(header, /^#define PERSIST_KEY_LEGACY_CRT_SOUND 1035$/m);
  assert.match(header, /^#define PERSIST_KEY_LEGACY_HOURLY_CHIME 1036$/m);
  const live = new Set(EXPECTED_PERSIST.values());
  for (const name
           of ['PERSIST_KEY_LEGACY_CRT', 'PERSIST_KEY_LEGACY_CRT_SOUND',
               'PERSIST_KEY_LEGACY_HOURLY_CHIME']) {
    assert.ok(!live.has(name), `${name} is retired and must not back a setting`);
  }
});

test('package.json messageKeys are exactly the keys messaging.c speaks', () => {
  const pkg = JSON.parse(readRepoFile('package.json'));
  const declared = pkg.pebble.messageKeys;
  assert.equal(new Set(declared).size, declared.length, 'duplicate messageKeys entries');
  const referenced = new Set([...messagingC.matchAll(/MESSAGE_KEY_([A-Z0-9_]+)/g)].map(m => m[1]));

  const undeclared = [...referenced].filter(k => !declared.includes(k));
  const unreferenced = declared.filter(k => !referenced.has(k));
  assert.deepEqual(undeclared, [], 'keys used in messaging.c but absent from messageKeys');
  assert.deepEqual(unreferenced, [], 'messageKeys entries messaging.c never references');
});

// The one sanctioned semantic join between the settings page and the C enum:
// which ComplicationDataSource each curated label stands for. Written out so
// a renumbered id on either side fails here naming the drifted pair; kept in
// OPTION_LABELS source order. (Option ids and labels are scraped on the
// config.js side — the semantic join itself can only be pinned by hand.)
const EXPECTED_SOURCE_LABELS = [
  ['DATA_SOURCE_EMPTY', 'Empty'],
  ['DATA_SOURCE_BATTERY', 'Battery'],
  ['DATA_SOURCE_BT_QT', 'Bluetooth + quiet time'],
  ['DATA_SOURCE_SHORT_DATE', 'Short date'],
  ['DATA_SOURCE_BEATS', '.beat time'],
  ['DATA_SOURCE_STEPS', 'Steps'],
  ['DATA_SOURCE_SLEEP', 'Sleep'],
  ['DATA_SOURCE_HEART_RATE', 'Heart rate'],
  ['DATA_SOURCE_ACTIVE_MINUTES', 'Active minutes'],
  ['DATA_SOURCE_WEATHER', 'Weather'],
  ['DATA_SOURCE_TEMP_HIGH_LOW', 'Next high/low'],
  ['DATA_SOURCE_WIND', 'Wind'],
  ['DATA_SOURCE_HUM_PCP', 'Humidity + precipitation'],
  ['DATA_SOURCE_AQI_UV', 'AQI + UV index'],
  ['DATA_SOURCE_FULL_DATE', 'Date'],
  ['DATA_SOURCE_WEATHER_FULL', 'Full weather'],
  ['DATA_SOURCE_STEPS_BAR', 'Steps progress'],
  ['DATA_SOURCE_BATTERY_BAR', 'Battery progress'],
  ['DATA_SOURCE_BLUETOOTH', 'Bluetooth status'],
  ['DATA_SOURCE_QUIET_TIME', 'Quiet time'],
  ['DATA_SOURCE_WEATHER_TEMP', 'Temperature'],
  ['DATA_SOURCE_WEATHER_PCP', 'Precipitation'],
  ['DATA_SOURCE_HUMIDITY', 'Humidity'],
  ['DATA_SOURCE_AQI', 'Air quality (AQI)'],
  ['DATA_SOURCE_UV', 'UV index'],
  ['DATA_SOURCE_WEEK_NUMBER', 'Week number'],
  ['DATA_SOURCE_SOLAR_HOUR_ANGLE', 'Solar hour angle'],
  ['DATA_SOURCE_SOLAR_ELEVATION', 'Solar elevation'],
  ['DATA_SOURCE_SOLAR_POSITION', 'Solar hour angle & elevation'],
  ['DATA_SOURCE_PLUGIN_1', 'Pebble complication 1'],
  ['DATA_SOURCE_PLUGIN_2', 'Pebble complication 2'],
  ['DATA_SOURCE_PLUGIN_3', 'Pebble complication 3'],
  ['DATA_SOURCE_PLUGIN_4', 'Pebble complication 4'],
  ['DATA_SOURCE_PLUGIN_5', 'Pebble complication 5'],
];

test('every slot option id Clay offers exists in ComplicationDataSource', () => {
  const ids = new Set(scrape.dataSourceIds().values());
  for (const id of scrape.claySlotOptionIds()) {
    assert.ok(ids.has(id), `Clay offers source id ${id}, absent from the enum`);
  }
});

test('the sources the phone fetches AQI for are the enum ids of AQI and AQI + UV', () => {
  const ids = scrape.dataSourceIds();
  const expected = [ids.get('DATA_SOURCE_AQI'), ids.get('DATA_SOURCE_AQI_UV')].map(String);
  assert.deepEqual(weather.AQI_SOURCES, expected);
});

test('the Clay label ↔ enum name join holds on both sides', () => {
  const ids = scrape.dataSourceIds();
  const joined = new Map();
  for (const [name, label] of EXPECTED_SOURCE_LABELS) {
    assert.ok(ids.has(name), `${name} no longer exists in the enum`);
    joined.set(ids.get(name), label);
  }
  assert.deepEqual(scrape.clayOptionLabels(), joined);
});

// The settings option groups' value↔label pairs are the second hand-written
// semantic join: permuting 'Imperial' ↔ 'Metric' (or DOS ↔ ISO) passes every
// other test while users get swapped behavior, so the pairs are pinned here
// verbatim. The theme radiogroup's values are checked against theme.h's
// THEME_SETTING_* enum below; which palette each id names stays hand-maintained.
const EXPECTED_SETTINGS_OPTIONS = {
  SETTINGS_THEME: [
    ['2', 'Norton (blue)'],
    ['1', 'Turbo Vision (light grey)'],
    ['3', 'Console (black)'],
    ['4', 'Navigator (dark grey)'],
    ['6', 'Amber (maroon)'],
  ],
  SETTINGS_NIGHT_THEME: [
    ['0', 'Off'],
    ['2', 'Norton (blue)'],
    ['1', 'Turbo Vision (light grey)'],
    ['3', 'Console (black)'],
    ['4', 'Navigator (dark grey)'],
    ['6', 'Amber (maroon)'],
  ],
  SETTINGS_UNITS: [['0', 'Imperial'], ['1', 'Metric']],
  SETTINGS_DATE_FORMAT: [
    ['0', '1970-12-31'],
    ['1', '31-12-1970'],
    ['2', 'DEC 31st, 1970'],
    ['3', 'No year'],
  ],
  SETTINGS_SHORT_DATE_FORMAT: [['0', '12-31'], ['1', '31-12']],
  SETTINGS_DOW_POSITION: [
    ['0', 'THU 1970-12-31'],
    ['1', '1970-12-31 THU'],
    ['2', 'Hidden'],
  ],
  SETTINGS_WEATHER_WINDOW: [
    ['0', 'Now'],
    ['2', '2 hours'],
    ['8', '8 hours'],
    ['12', '12 hours'],
    ['24', '24 hours'],
  ],
};

test('every settings select or radiogroup offers exactly the pinned value ↔ label pairs', () => {
  const actual = {};
  for (const section of config) {
    for (const item of section.items || []) {
      if ((item.type === 'select' || item.type === 'radiogroup') &&
          /^SETTINGS_/.test(item.messageKey)) {
        assert.ok(!actual[item.messageKey], `duplicate option group for ${item.messageKey}`);
        actual[item.messageKey] = item.options.map(o => [String(o.value), o.label]);
      }
    }
  }
  assert.deepEqual(
      Object.keys(actual).sort(), Object.keys(EXPECTED_SETTINGS_OPTIONS).sort(),
      'the eight settings option groups drifted');
  for (const [key, expected] of Object.entries(EXPECTED_SETTINGS_OPTIONS)) {
    assert.deepEqual(actual[key], expected, `option pair drift in ${key}`);
  }
});

test('the on/off settings are toggles that default to off', () => {
  const toggles = [];
  for (const section of config) {
    for (const item of section.items || []) {
      if (item.type === 'toggle') toggles.push(item);
    }
  }
  assert.deepEqual(
      toggles.map(t => t.messageKey).sort(),
      ['SETTINGS_CRT_ABERRATION', 'SETTINGS_CRT_CURVATURE', 'SETTINGS_CRT_DEGAUSS']);
  for (const t of toggles) assert.strictEqual(t.defaultValue, false, t.messageKey);
});

test('the volume settings are 0-100 sliders with the pinned defaults', () => {
  const sliders = {};
  for (const section of config) {
    for (const item of section.items || []) {
      if (item.type === 'slider') sliders[item.messageKey] = item;
    }
  }
  assert.deepEqual(
      Object.keys(sliders).sort(), ['SETTINGS_CHIME_VOLUME', 'SETTINGS_DEGAUSS_VOLUME']);
  for (const [key, def] of [['SETTINGS_DEGAUSS_VOLUME', 10], ['SETTINGS_CHIME_VOLUME', 0]]) {
    const {min, max, step, defaultValue} = sliders[key];
    assert.deepEqual(
        {min, max, step, defaultValue}, {min: 0, max: 100, step: 1, defaultValue: def}, key);
  }
});

function findThemeValues() {
  for (const section of config) {
    for (const item of section.items || []) {
      if (item.messageKey === 'SETTINGS_THEME') return item.options.map(o => String(o.value));
    }
  }
  assert.fail('SETTINGS_THEME option group missing');
}

test('the units radiogroup\'s values carry the same semantics as data.h\'s defines', () => {
  // The join that actually decides C behavior: the option value labeled
  // 'Metric' must be data.h's UNITS_METRIC, likewise Imperial.
  const dataH = readRepoFile('src/c/data.h');
  const defines = new Map();
  for (const m of dataH.matchAll(/^#define (UNITS_(?:IMPERIAL|METRIC)) (\d+)$/gm)) {
    defines.set(m[1], m[2]);
  }
  assert.equal(defines.size, 2, 'UNITS_* defines not parsed — pattern drift?');
  const options = new Map(EXPECTED_SETTINGS_OPTIONS.SETTINGS_UNITS.map(([v, l]) => [l, v]));
  assert.equal(defines.get('UNITS_IMPERIAL'), options.get('Imperial'));
  assert.equal(defines.get('UNITS_METRIC'), options.get('Metric'));
});

test('the theme radiogroup\'s values are exactly the THEME_SETTING_* enum values', () => {
  const offered = findThemeValues();
  assert.deepEqual([...offered].sort(), [...scrape.themeSettingValues().values()].sort());
});

test('the night theme select offers Off plus exactly the theme values', () => {
  const night = EXPECTED_SETTINGS_OPTIONS.SETTINGS_NIGHT_THEME.map(([v]) => v);
  assert.equal(night[0], '0');
  assert.deepEqual(night.slice(1).sort(), [...scrape.themeSettingValues().values()].sort());
});

test('the C boot defaults equal the Clay shipped defaults', () => {
  const boots = scrape.cBootDefaults();  // 17 entries; the scraper asserts its own coverage
  const shipped = new Map();
  for (const section of config) {
    for (const item of section.items || []) {
      if (item.messageKey)
        shipped.set(
            item.messageKey,
            String(item.type === 'toggle' ? +item.defaultValue : item.defaultValue));
    }
  }
  // CHIME_TEST is an action flag with no C-side setting to boot from; pinned
  // in config.test.js instead.
  shipped.delete('CHIME_TEST');
  // Window titles are strings, outside the scraper's reach: the watch boots
  // them empty (data.c), so the page must ship them empty.
  for (const key of ['SLOT_1', 'SLOT_2', 'SLOT_3', 'SLOT_4', 'SLOT_5', 'SLOT_6']) {
    assert.equal(shipped.get(key + '_LABEL'), '', key + '_LABEL');
    shipped.delete(key + '_LABEL');
  }
  assert.deepEqual(shipped, boots);
});
