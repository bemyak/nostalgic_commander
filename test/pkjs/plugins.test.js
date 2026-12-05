'use strict';

// Host tests for the phone-side Pebble complications half (src/pkjs/plugins.js).
// Payloads are as the built-in plugins send them (SDK 4.44 emulator).

const {test} = require('node:test');
const assert = require('node:assert/strict');
const plugins = require('../../src/pkjs/plugins.js');

test('the windows ask for the list entries their slots hold, once each', () => {
  assert.deepEqual(plugins.wantedEntries({}), []);
  assert.deepEqual(plugins.wantedEntries({SLOT_1: '5', SLOT_3: '41', SLOT_6: '39'}), [0, 2]);
  assert.deepEqual(plugins.wantedEntries({SLOT_2: 43, SLOT_4: '43'}), [4]);
  assert.deepEqual(plugins.wantedEntries({SLOT_5: '44'}), [], 'past the fifth entry');
});

test('the list reads as category, item, instance and property per entry', () => {
  const entry = (category, item, index, property) => ({
    properties: {
      category: {shortText: {text: category}},
      item: {shortText: {text: item}},
      index: {numericValue: {value: index}},
      property: {shortText: {text: property}},
    },
  });
  const envelope = {
    instances: [
      entry('weather', 'location', 0, 'temperature'),
      entry('phone', 'phone_state', 0, 'battery_level')
    ]
  };
  assert.deepEqual(plugins.entriesFrom(envelope), [
    {category: 'weather', item: 'location', index: 0, property: 'temperature'},
    {category: 'phone', item: 'phone_state', index: 0, property: 'battery_level'},
  ]);
  assert.deepEqual(plugins.entriesFrom({instances: []}), []);
});

test('a reading travels as every shape the face can show, in hundredths', () => {
  assert.deepEqual(
      plugins.entryMessage(1, 'battery_level', {
        shortText: {text: '87%'},
        numericValue: {value: 87, unit: '%', min: 0, max: 100},
      }),
      {
        PLUGIN_INDEX: 1,
        PLUGIN_PROPERTY: 'battery_level',
        PLUGIN_TEXT: '87%',
        PLUGIN_VALUE: 8700,
        PLUGIN_UNIT: '%',
        PLUGIN_MIN: 0,
        PLUGIN_MAX: 10000,
      });
  assert.deepEqual(
      plugins.entryMessage(0, 'uv_index', {numericValue: {value: 5.25}}),
      {PLUGIN_INDEX: 0, PLUGIN_PROPERTY: 'uv_index', PLUGIN_VALUE: 525});
  assert.deepEqual(
      plugins.entryMessage(2, 'wifi', {boolean: {value: true}, shortText: {text: 'Wi-Fi'}}),
      {PLUGIN_INDEX: 2, PLUGIN_PROPERTY: 'wifi', PLUGIN_STATE: 1, PLUGIN_TEXT: 'Wi-Fi'});
  assert.deepEqual(
      plugins.entryMessage(3, 'starts_at', {timestamp: {value: 1796374800}}),
      {PLUGIN_INDEX: 3, PLUGIN_PROPERTY: 'starts_at', PLUGIN_TIME: 1796374800});
});

test('long text travels only when the plugin has nothing shorter', () => {
  assert.equal(
      plugins.entryMessage(0, 'condition_code', {longText: {text: 'partly_cloudy'}}).PLUGIN_TEXT,
      'partly_cloudy');
  assert.equal(
      plugins
          .entryMessage(0, 'temperature', {
            longText: {text: 'Eighteen degrees'},
            numericValue: {value: 18, unit: '°C'},
          })
          .PLUGIN_TEXT,
      undefined);
});

test('an entry without a reading is its index, and the property if known', () => {
  assert.deepEqual(plugins.entryMessage(4), {PLUGIN_INDEX: 4});
  assert.deepEqual(
      plugins.entryMessage(0, 'temperature'), {PLUGIN_INDEX: 0, PLUGIN_PROPERTY: 'temperature'});
  assert.deepEqual(
      plugins.entryMessage(0, 'temperature', {}),
      {PLUGIN_INDEX: 0, PLUGIN_PROPERTY: 'temperature'});
});

test('text keeps to the font: ASCII and the degree sign, accents dropped', () => {
  assert.equal(plugins.fitGlyphs('Zürich'), 'Zurich');
  assert.equal(plugins.fitGlyphs('Café ☕  open'), 'Cafe open');
  assert.equal(plugins.fitGlyphs('-3°C'), '-3°C');
  assert.equal(plugins.fitGlyphs('Wi‑Fi'), 'WiFi');  // a non-breaking hyphen has no glyph
});

test('text is never wider than the centre window', () => {
  const long = 'Light rain through the evening and overnight';
  const fitted = plugins.fitGlyphs(long);
  assert.ok(fitted.length <= plugins.MAX_CELLS);
  assert.ok(long.startsWith(fitted));
  assert.ok(!fitted.endsWith(' '));
});
