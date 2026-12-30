#ifndef GTK3_PORTABLE_KEYVALS_H
#define GTK3_PORTABLE_KEYVALS_H
#include <stdlib.h>
#include <string.h>

// GDK uses both historical X keysyms and Unicode-tagged key values. Case
// conversion of tagged characters can produce a historical keysym again.
typedef struct {
  unsigned first, last, stride, mapped;
} KeyRange;

typedef struct {
  unsigned code;
  const char *name;
} KeyName;

typedef struct {
  unsigned code, index;
} KeyNumber;

#include "keymap.h"
#define translate(table, key, other)                                                   \
  key_lookup(table, sizeof(table) / sizeof(table[0]), key, other)

static unsigned key_lookup(const KeyRange *table, int count, unsigned key,
                           unsigned other) {
  int start = 0;
  while (start < count) {
    int mid = start + (count - start) / 2;
    const KeyRange *row = table + mid;
    if (key < row->first) {
      count = mid;
    } else if (key > row->last) {
      start = mid + 1;
    } else {
      unsigned offset = key - row->first;
      return offset % row->stride ? other : row->mapped + offset;
    }
  }
  return other;
}

static int tagged(unsigned key) {
  return (key >> 24) == 1;
}

static double to_unicode(double value) {
  unsigned key = (unsigned)value;
  return tagged(key) ? key & 0xffffff : translate(key_unicode, key, 0);
}

static double from_unicode(double value) {
  unsigned code = (unsigned)value;
  return translate(unicode_key, code, code | 0x1000000);
}

static double upper_key(double value) {
  unsigned key = (unsigned)value;
  return tagged(key) ? translate(unicode_upper, key, from_unicode(key & 0xffffff))
                     : translate(key_upper, key, key);
}

static double lower_key(double value) {
  unsigned key = (unsigned)value;
  return tagged(key) ? translate(unicode_lower, key, from_unicode(key & 0xffffff))
                     : translate(key_lower, key, key);
}

static Value key_case(double value) {
  return zx_props("lower", lower_key(value), "upper", upper_key(value));
}

static Value is_upper(double value) {
  return zx_bool(value != 0 && value == upper_key(value));
}

static Value is_lower(double value) {
  return zx_bool(value != 0 && value == lower_key(value));
}

static Value key_name(double value) {
  unsigned key = (unsigned)value;
  if (!key) {
    return zx_null();
  }
  int start = 0, end = sizeof(by_number) / sizeof(by_number[0]);
  while (start < end) {
    int mid = start + (end - start) / 2;
    if (key < by_number[mid].code) {
      end = mid;
    } else if (key > by_number[mid].code) {
      start = mid + 1;
    } else {
      return zx(by_name[by_number[mid].index].name);
    }
  }
  int unicode = tagged(key);
  const char *digits = unicode ? "0123456789ABCDEF" : "0123456789abcdef";
  unsigned code = unicode ? key & 0xffffff : key;
  char buffer[11];
  int endpos = 10;
  buffer[10] = 0;
  do {
    buffer[--endpos] = digits[code & 15];
    code >>= 4;
  } while (code || (unicode && endpos > 6));
  buffer[--endpos] = unicode ? '+' : 'x';
  buffer[--endpos] = unicode ? 'U' : '0';
  return zx(buffer + endpos);
}

static double key_from_name(Value name) {
  if (!zxv_is_string(name)) {
    return 0;
  }
  char *storage = zxv_utf8(name);
  const char *text = storage;
  if (strncmp(text, "XF86", 4) == 0) {
    text += 4;
  }
  int start = 0, end = sizeof(by_name) / sizeof(by_name[0]);
  unsigned key = 0xffffff;
  while (start < end) {
    int mid = start + (end - start) / 2, order = strcmp(text, by_name[mid].name);
    if (order < 0) {
      end = mid;
    } else if (order > 0) {
      start = mid + 1;
    } else {
      key = by_name[mid].code;
      break;
    }
  }
  free(storage);
  return key;
}

#undef translate
#endif
