'use strict';

// Pebble complications: the user's own list of readings in the Pebble app
// (Settings, Plugins, Complications, up to five), read through the Plugins
// API. This half is pure: which entries the face's windows show, and what the
// watch gets from one. index.js does the subscribing; the watch presents.

// ComplicationDataSource ids of "Pebble complication 1" to 5 (data.h).
var FIRST_SOURCE = 39;
var COUNT = 5;
var SLOT_KEYS = ['SLOT_1', 'SLOT_2', 'SLOT_3', 'SLOT_4', 'SLOT_5', 'SLOT_6'];
// A centre window's width in glyph cells: no window shows more. Narrower
// windows fit the text themselves (drawing.c's fit_to_cells).
var MAX_CELLS = 22;

/** List entries (0-based) the windows in these Clay settings show. */
function wantedEntries(settings) {
  var wanted = [];
  SLOT_KEYS.forEach(function(key) {
    var n = Number(settings[key]) - FIRST_SOURCE;
    if (n >= 0 && n < COUNT && wanted.indexOf(n) === -1) wanted.push(n);
  });
  return wanted.sort();
}

function textOf(payloads) { return payloads && payloads.shortText ? payloads.shortText.text : ''; }

/** The user's list from preferences/complications: {category, item, index, property} per entry. */
function entriesFrom(envelope) {
  return ((envelope && envelope.instances) || []).slice(0, COUNT).map(function(instance) {
    var p = instance.properties || {};
    return {
      category: textOf(p.category),
      item: textOf(p.item),
      index: p.index && p.index.numericValue ? p.index.numericValue.value : 0,
      property: textOf(p.property),
    };
  });
}

/**
 * Text the face's font can draw: accents dropped, anything else outside
 * printable ASCII and the degree sign removed, spaces collapsed, and no wider
 * than the widest window.
 */
function fitGlyphs(text) {
  var s = String(text);
  if (s.normalize) s = s.normalize('NFD').replace(/[\u0300-\u036f]/g, '');
  s = s.replace(/[^\x20-\x7E°]/g, '').replace(/\s+/g, ' ').trim();
  return s.slice(0, MAX_CELLS).trim();
}

function isNumber(v) { return typeof v === 'number' && isFinite(v); }

function hundredths(v) { return Math.round(v * 100); }

/**
 * One entry's reading as the watch takes it: every shape the face can show,
 * in the font's glyphs and whole hundredths, and the property it reads, for
 * the window's default title. The watch picks the shape to show. Long text
 * travels only when the plugin has nothing shorter.
 */
function entryMessage(n, property, payloads) {
  var message = {PLUGIN_INDEX: n};
  if (property) message.PLUGIN_PROPERTY = fitGlyphs(property);
  var p = payloads || {};
  if (p.boolean) message.PLUGIN_STATE = p.boolean.value ? 1 : 0;
  var number = p.numericValue;
  if (number && isNumber(number.value)) {
    message.PLUGIN_VALUE = hundredths(number.value);
    if (number.unit) message.PLUGIN_UNIT = fitGlyphs(number.unit);
    if (isNumber(number.min) && isNumber(number.max)) {
      message.PLUGIN_MIN = hundredths(number.min);
      message.PLUGIN_MAX = hundredths(number.max);
    }
  }
  if (p.timestamp && isNumber(p.timestamp.value)) {
    message.PLUGIN_TIME = Math.round(p.timestamp.value);
  }
  var text = p.shortText ? p.shortText.text : '';
  if (!text && p.longText && !('PLUGIN_VALUE' in message) && !('PLUGIN_TIME' in message)) {
    text = p.longText.text;
  }
  text = fitGlyphs(text || '');
  if (text) message.PLUGIN_TEXT = text;
  return message;
}

module.exports = {
  FIRST_SOURCE : FIRST_SOURCE,
  COUNT : COUNT,
  MAX_CELLS : MAX_CELLS,
  wantedEntries : wantedEntries,
  entriesFrom : entriesFrom,
  fitGlyphs : fitGlyphs,
  entryMessage : entryMessage,
};
