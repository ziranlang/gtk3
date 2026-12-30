// GTK 3.24.49 (LGPL-2.1+) semantics implemented with the portable GDK tables.
#include "keyvals.h"

// Default XKB US layout. Enumerate GdkKeymap keycodes 8..255 on Xvfb, then
// resolve each distinct keysym with gtk_accelerator_parse_with_keycode.
static const struct {
  unsigned key, code;
} accel_codes[] = {
    {32, 65},         {33, 10},         {34, 48},         {35, 12},
    {36, 13},         {37, 14},         {38, 16},         {39, 48},
    {40, 187},        {41, 188},        {42, 17},         {43, 21},
    {44, 59},         {45, 20},         {46, 60},         {47, 61},
    {48, 19},         {49, 10},         {50, 11},         {51, 12},
    {52, 13},         {53, 14},         {54, 15},         {55, 16},
    {56, 17},         {57, 18},         {58, 47},         {59, 47},
    {60, 94},         {61, 21},         {62, 60},         {62, 94},
    {63, 61},         {64, 11},         {91, 34},         {92, 51},
    {93, 35},         {94, 15},         {95, 20},         {96, 49},
    {97, 38},         {98, 56},         {99, 54},         {100, 40},
    {101, 26},        {102, 41},        {103, 42},        {104, 43},
    {105, 31},        {106, 44},        {107, 45},        {108, 46},
    {109, 58},        {110, 57},        {111, 32},        {112, 33},
    {113, 24},        {114, 27},        {115, 39},        {116, 28},
    {117, 30},        {118, 55},        {119, 25},        {120, 53},
    {121, 29},        {122, 52},        {123, 34},        {124, 51},
    {124, 94},        {125, 35},        {126, 49},        {166, 94},
    {177, 126},       {65027, 92},      {65041, 203},     {65056, 23},
    {65288, 22},      {65289, 23},      {65290, 109},     {65293, 36},
    {65299, 127},     {65300, 78},      {65301, 107},     {65307, 9},
    {65314, 102},     {65315, 100},     {65317, 99},      {65318, 98},
    {65319, 101},     {65329, 130},     {65332, 131},     {65360, 110},
    {65361, 113},     {65362, 111},     {65363, 114},     {65364, 116},
    {65365, 112},     {65366, 117},     {65367, 115},     {65377, 107},
    {65377, 218},     {65379, 118},     {65381, 139},     {65382, 137},
    {65382, 190},     {65383, 135},     {65384, 144},     {65385, 136},
    {65385, 231},     {65386, 146},     {65387, 127},     {65407, 77},
    {65421, 104},     {65429, 79},      {65430, 83},      {65431, 80},
    {65432, 85},      {65433, 88},      {65434, 81},      {65435, 89},
    {65436, 87},      {65437, 84},      {65438, 90},      {65439, 91},
    {65450, 63},      {65451, 86},      {65453, 82},      {65454, 129},
    {65455, 106},     {65456, 90},      {65457, 87},      {65458, 88},
    {65459, 89},      {65460, 83},      {65461, 84},      {65462, 85},
    {65463, 79},      {65464, 80},      {65465, 81},      {65469, 125},
    {65470, 67},      {65471, 68},      {65472, 69},      {65473, 70},
    {65474, 71},      {65475, 72},      {65476, 73},      {65477, 74},
    {65478, 75},      {65479, 76},      {65480, 95},      {65481, 96},
    {65505, 50},      {65506, 62},      {65507, 37},      {65508, 105},
    {65509, 66},      {65511, 64},      {65511, 205},     {65512, 108},
    {65513, 64},      {65514, 108},     {65515, 133},     {65516, 134},
    {65517, 207},     {65535, 119},     {269024769, 67},  {269024770, 68},
    {269024771, 69},  {269024772, 70},  {269024773, 71},  {269024774, 72},
    {269024775, 73},  {269024776, 74},  {269024777, 75},  {269024778, 76},
    {269024779, 95},  {269024780, 96},  {269024800, 106}, {269024801, 63},
    {269024802, 249}, {269024803, 250}, {269025026, 233}, {269025027, 232},
    {269025028, 236}, {269025029, 238}, {269025030, 237}, {269025041, 122},
    {269025042, 121}, {269025043, 123}, {269025044, 172}, {269025044, 208},
    {269025044, 215}, {269025045, 174}, {269025046, 173}, {269025047, 171},
    {269025048, 180}, {269025049, 163}, {269025049, 223}, {269025051, 225},
    {269025052, 175}, {269025053, 148}, {269025062, 166}, {269025063, 167},
    {269025066, 124}, {269025067, 151}, {269025068, 169}, {269025068, 170},
    {269025069, 160}, {269025070, 158}, {269025071, 150}, {269025072, 164},
    {269025073, 209}, {269025074, 234}, {269025075, 165}, {269025078, 229},
    {269025084, 227}, {269025086, 176}, {269025089, 156}, {269025090, 157},
    {269025091, 210}, {269025092, 211}, {269025093, 192}, {269025094, 193},
    {269025095, 194}, {269025096, 195}, {269025097, 196}, {269025098, 128},
    {269025099, 212}, {269025110, 182}, {269025110, 214}, {269025111, 141},
    {269025112, 145}, {269025113, 235}, {269025114, 159}, {269025115, 243},
    {269025117, 152}, {269025118, 228}, {269025119, 226}, {269025125, 147},
    {269025128, 189}, {269025131, 142}, {269025133, 143}, {269025134, 177},
    {269025138, 240}, {269025139, 181}, {269025140, 161}, {269025143, 242},
    {269025144, 185}, {269025145, 186}, {269025147, 153}, {269025147, 239},
    {269025151, 162}, {269025153, 179}, {269025153, 191}, {269025162, 155},
    {269025166, 224}, {269025167, 220}, {269025168, 241}, {269025171, 244},
    {269025172, 245}, {269025173, 246}, {269025174, 247}, {269025175, 216},
    {269025191, 213}, {269025193, 199}, {269025200, 200}, {269025201, 201},
    {269025202, 198},
};

static double api_accelerator_get_default_mod_mask(void) {
  return zx_number(control_get(environment(), zx("accelMask"), zx(0x1c00000d)));
}

static void api_accelerator_set_default_mod_mask(double mask) {
  zx_set(environment(), "accelMask", (unsigned)mask | 13);
}

static Value api_accelerator_valid(double value, double mods) {
  unsigned k = value;
  if (k < 32 || (k >= 0xffe1 && k <= 0xffee) ||
      (!mods && ((k >= 0xff51 && k <= 0xff54) || (k >= 0xff96 && k <= 0xff99)))) {
    return zx_bool(0);
  }
  switch (k) {
  case 0xfe01:
  case 0xfe03:
  case 0xfe08:
  case 0xfe0a:
  case 0xfe0c:
  case 0xfe0e:
  case 0xfe20:
  case 0xfe7a:
  case 0xfed0:
  case 0xfed1:
  case 0xfed2:
  case 0xfed4:
  case 0xfed5:
  case 0xff09:
  case 0xff14:
  case 0xff15:
  case 0xff20:
  case 0xff7e:
  case 0xff7f:
  case 0xff89:
    return zx_bool(0);
  }
  return zx_bool(1);
}

typedef struct {
  const char *name;
  unsigned mask;
} AccelModifier;

static const AccelModifier accel_mods[] = {
    {"Release", 1u << 30}, {"Primary", 4},      {"Shift", 1},        {"Alt", 8},
    {"Mod2", 16},          {"Mod3", 32},        {"Mod4", 64},        {"Mod5", 128},
    {"Meta", 1u << 28},    {"Hyper", 1u << 27}, {"Super", 1u << 26}, {"Ctrl", 4},
    {"Control", 4},        {"Ctl", 4},          {"Shft", 1},         {"Mod1", 8}};

static unsigned accel_modifier(const char *s, int n) {
  for (int i = 0; i < (int)(sizeof(accel_mods) / sizeof(accel_mods[0])); i++) {
    const char *name = accel_mods[i].name;
    if ((int)strlen(name) != n) {
      continue;
    }
    int j = 0;
    while (j < n && (s[j] | 32) == (name[j] | 32)) {
      j++;
    }
    if (j == n) {
      return accel_mods[i].mask;
    }
  }
  return 0;
}

static int accel_digit(int c) {
  if (c >= '0' && c <= '9') {
    return c - '0';
  }
  c |= 32;
  return c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1;
}

static Value accel_parse(Value input, int physical) {
  char *storage = zxv_utf8(input), *s = storage;
  Value codes = zx_array();
  unsigned key = 0, mods = 0;
  int valid = 1;
  while (*s == '<') {
    char *end = strchr(s, '>');
    unsigned mask = end ? accel_modifier(s + 1, end - s - 1) : 0;
    if (!mask) {
      valid = 0;
      break;
    }
    mods |= mask;
    s = end + 1;
  }
  if (valid && *s) {
    if (physical && s[0] == '0' && s[1] == 'x' && s[2] && s[3]) {
      int hi = accel_digit(s[2]), lo = accel_digit(s[3]);
      valid = hi >= 0 && lo >= 0 && (hi || lo);
      if (valid) {
        zxv_append(codes, zx(hi * 16 + lo));
      }
    } else {
      key = lower_key(key_from_name(zxv_string(s)));
      valid = key != 0xffffff;
      if (physical) {
        for (int i = 0; i < (int)(sizeof(accel_codes) / sizeof(accel_codes[0])); i++) {
          if (accel_codes[i].key == key) {
            zxv_append(codes, zx(accel_codes[i].code));
          }
        }
        valid = zxv_length(codes) > 0;
      }
    }
  }
  free(storage);
  return zx_props("key", valid ? key : 0, "mods", valid ? mods : 0, "keycodes", codes);
}

static Value api_accelerator_parse(Value text) {
  return accel_parse(text, 0);
}

static Value api_accelerator_parse_with_keycode(Value text) {
  return accel_parse(text, 1);
}

// A label uses printable uppercase Unicode, while a name uses a GDK keysym.
static void accel_character(char *out, unsigned c) {
  if (c < 128) {
    out[0] = c;
    out[1] = 0;
    return;
  }
  int n = c < 2048 ? 1 : c < 65536 ? 2 : 3;
  out[n + 1] = 0;
  for (int i = n; i > 0; i--) {
    out[i] = 128 | (c & 63);
    c >>= 6;
  }
  out[0] = (n == 1 ? 192 : n == 2 ? 224 : 240) | c;
}

static Value accel_format(unsigned key, unsigned mods, int label) {
  // Bounded by the eleven canonical modifier names and the GDK name table.
  char out[256];
  out[0] = 0;
  const int order[] = {2, 11, 3, 4, 5, 6, 7, 10, 9, 8};
  for (int i = 0; i < (label ? 10 : 11); i++) {
    int j = label ? order[i] : i;
    if (!(mods & accel_mods[j].mask)) {
      continue;
    }
    if (label) {
      if (*out) {
        strcat(out, "+");
      }
    } else {
      strcat(out, "<");
    }
    strcat(out, accel_mods[j].name);
    if (!label) {
      strcat(out, ">");
    }
  }
  if (!key) {
    return zxv_string(out);
  }
  if (label && *out) {
    strcat(out, "+");
  }
  unsigned c = to_unicode(upper_key(key));
  if (label && key >= 0xff80 && key <= 0xffbd) {
    strcat(out, "KP ");
  }
  if (label && c == 32) {
    strcat(out, "Space");
  } else if (label && c == 92) {
    strcat(out, "Backslash");
  } else if (label && c >= 33 && c != 127 && c <= 0x10ffff) {
    accel_character(out + strlen(out), c);
  } else {
    char *name = zxv_utf8(key_name(lower_key(key)));
    char *s = name;
    if (label) {
      if (!strncmp(s, "ISO_", 4)) {
        s += 4;
      } else if (!strncmp(s, "KP_", 3)) {
        s += 3;
      }
      for (int i = 0; s[i]; i++) {
        if (s[i] == '_') {
          s[i] = ' ';
        }
      }
    }
    strcat(out, s);
    free(name);
  }
  return zxv_string(out);
}

static Value api_accelerator_name(double key, double mods) {
  return accel_format(key, mods, 0);
}

static Value api_accelerator_get_label(double key, double mods) {
  return accel_format(key, mods, 1);
}

static Value accel_physical(double key, unsigned code, double mods, int label) {
  Value text = accel_format(key, mods, label);
  if (key) {
    return text;
  }
  char *s = zxv_utf8(text);
  char out[128];
  strcpy(out, s);
  free(s);
  int n = strlen(out);
  out[n++] = '0';
  out[n++] = 'x';
  int digits = 2;
  while (digits < 8 && (code >> (digits * 4))) {
    digits++;
  }
  for (int i = digits - 1; i >= 0; i--) {
    out[n++] = "0123456789abcdef"[(code >> (i * 4)) & 15];
  }
  out[n] = 0;
  return zxv_string(out);
}

static Value api_accelerator_name_with_keycode(Value display, double key, double code,
                                               double mods) {
  return accel_physical(key, code, mods, 0);
}

static Value api_accelerator_get_label_with_keycode(Value display, double key,
                                                    double code, double mods) {
  return accel_physical(key, code, mods, 1);
}

static Value api_accel_map_get(void) {
  return record_field(environment(), zx("accelMap"));
}

static Value accel_paths(void) {
  return record_field(api_accel_map_get(), zx("paths"));
}

static Value accel_key(double key, double mods, double flags) {
  return zx_props("key", key, "mods", mods, "flags", flags);
}

static int accel_matches(Value e, double key, double mods) {
  return metric(e, zx("key")) == key && metric(e, zx("mods")) == mods;
}

static Value accel_connections(void) {
  return member_list(api_accel_map_get(), zx("connections"));
}

static Value api_accel_group_new(void) {
  return zx_props("gtkClass", "GtkAccelGroup", "mask",
                  api_accelerator_get_default_mod_mask(), "locks", 0);
}

static double api_accel_group_get_modifier_mask(Value group) {
  return metric(group, zx("mask"));
}

static Value api_accel_group_get_is_locked(Value group) {
  return zx_bool(metric(group, zx("locks")) > 0);
}

static void api_accel_group_lock(Value group) {
  zx_set(group, "locks", metric(group, zx("locks")) + 1);
}

static void api_accel_group_unlock(Value group) {
  zx_set(group, "locks", larger(0, metric(group, zx("locks")) - 1));
}

static Value api_accel_group_from_accel_closure(Value closure) {
  Value list = accel_connections();
  for (int i = 0; i < zxv_length(list); i++) {
    Value e = zx_get(list, i);
    if (zx_equal(zx_get(e, "closure"), closure)) {
      return zx_get(e, "group");
    }
  }
  return zx_null();
}

static void accel_notify(Value e) {
  if (metric(e, zx("key"))) {
    dispatch(zx_get(e, "group"), zx("accel-changed"), 3, zx_get(e, "key"),
             zx_get(e, "mods"), zx_get(e, "closure"));
  }
}

static void accel_connect(Value group, double key, double mods, double flags,
                          Value closure, Value path) {
  if (!zxv_truth(closure) || zxv_truth(api_accel_group_from_accel_closure(closure))) {
    return;
  }
  Value e = accel_key(lower_key(key), mods, flags);
  zx_set(e, "closure", closure);
  zx_set(e, "group", group);
  zx_set(e, "path", path);
  zxv_append(accel_connections(), e);
  accel_notify(e);
}

static void api_accel_group_connect(Value group, double key, double mods, double flags,
                                    Value closure) {
  if (key) {
    accel_connect(group, key, mods, flags, closure, zx_null());
  }
}

static Value api_accel_group_disconnect(Value group, Value closure) {
  Value list = accel_connections();
  for (int i = 0; i < zxv_length(list); i++) {
    Value e = zx_get(list, i);
    if (zx_equal(zx_get(e, "group"), group) &&
        zx_equal(zx_get(e, "closure"), closure)) {
      zxv_splice(list, i, 1, zxv_undefined());
      accel_notify(e);
      return zx_bool(1);
    }
  }
  return zx_bool(0);
}

static Value api_accel_group_query(Value group, double key, double mods) {
  Value result = zx_array(), list = accel_connections();
  for (int i = 0; i < zxv_length(list); i++) {
    Value e = zx_get(list, i);
    if (zx_equal(zx_get(e, "group"), group) && accel_matches(e, lower_key(key), mods)) {
      zxv_append(result, e);
    }
  }
  return result;
}

static Value api_accel_group_disconnect_key(Value group, double key, double mods) {
  Value entries = api_accel_group_query(group, key, mods);
  for (int i = 0; i < zxv_length(entries); i++) {
    api_accel_group_disconnect(group, zx_get(zx_get(entries, i), "closure"));
  }
  return zx_bool(zxv_length(entries) > 0);
}

static Value api_accel_group_find(Value group, Value fn, Value data) {
  Value list = member_copy(api_accel_map_get(), zx("connections"));
  for (int i = 0; i < zxv_length(list); i++) {
    Value e = zx_get(list, i);
    if (zx_equal(zx_get(e, "group"), group) &&
        zxv_truth(zx_call(fn, e, zx_get(e, "closure"), data))) {
      return e;
    }
  }
  return zx_null();
}

static Value api_accel_group_activate(Value group, Value detail, Value object,
                                      double key, double mods) {
  if (zxv_is_string(detail) && !zx_equal(detail, api_accelerator_name(key, mods))) {
    return zx_bool(0);
  }
  Value entries = api_accel_group_query(group, key, mods);
  for (int i = 0; i < zxv_length(entries); i++) {
    Value e = zx_get(entries, i);
    if (zxv_index(accel_connections(), e, 0) < 0) {
      continue;
    }
    Value closure = zx_get(e, "closure"), widget = zx_get(closure, "accelWidget");
    if (zxv_truth(widget)) {
      if (!zxv_truth(api_widget_can_activate_accel(widget, 0))) {
        continue;
      }
      Value signal = zx_get(closure, "signal");
      if (zx_equal(signal, "clicked")) {
        click(widget);
      } else if (!zx_equal(signal, "activate") || !zxv_truth(activate(widget))) {
        emit_signal(widget, signal);
      }
      return zx_bool(1);
    }
    if (zxv_truth(zx_call(closure, group, object, key, mods))) {
      return zx_bool(1);
    }
  }
  return zx_bool(0);
}

static Value api_accel_groups_from_object(Value object) {
  Value list = member_list(object, zx("accelGroups")), groups = zx_array();
  for (int i = zxv_length(list) - 1; i >= 0; i--) {
    zxv_append(groups, zx_get(list, i));
  }
  return groups;
}

static Value api_accel_groups_activate(Value object, double key, double mods) {
  if (zxv_truth(api_accelerator_valid(key, mods))) {
    Value groups = api_accel_groups_from_object(object);
    for (int i = 0; i < zxv_length(groups); i++) {
      if (zxv_truth(api_accel_group_activate(zx_get(groups, i), zx_null(), object, key,
                                             mods))) {
        return zx_bool(1);
      }
    }
  }
  return zx_bool(0);
}

static Value api_accel_map_lookup_entry(Value path) {
  Value e = zx_get(accel_paths(), path);
  return zxv_truth(e) ? accel_key(metric(e, zx("key")), metric(e, zx("mods")), 0)
                      : zx_null();
}

static void accel_map_update(Value path, Value e, double key, double mods) {
  zx_set(e, "key", key);
  zx_set(e, "mods", mods);
  Value list = member_copy(api_accel_map_get(), zx("connections"));
  for (int i = 0; i < zxv_length(list); i++) {
    Value link = zx_get(list, i);
    if (zx_equal(zx_get(link, "path"), path)) {
      accel_notify(link);
      zx_set(link, "key", lower_key(key));
      zx_set(link, "mods", mods);
      accel_notify(link);
    }
  }
  dispatch(api_accel_map_get(), zx("changed"), 3, path, zx(key), zx(mods));
}

static void api_accel_map_add_entry(Value path, double key, double mods) {
  if (zxv_char_code(path, 0) != '<') {
    return;
  }
  mods = key ? ((unsigned)mods & (unsigned)api_accelerator_get_default_mod_mask()) : 0;
  Value e = zx_get(accel_paths(), path);
  if (zxv_truth(e) && metric(e, zx("defaultKey"))) {
    return;
  }
  if (!zxv_truth(e)) {
    e = zx_object();
    zx_set(accel_paths(), path, e);
  }
  zx_set(e, "defaultKey", key);
  zx_set(e, "defaultMods", mods);
  if (!zxv_truth(zx_get(e, "changed"))) {
    accel_map_update(path, e, key, mods);
  }
}

static void api_accel_group_connect_by_path(Value group, Value path, Value closure) {
  if (!zxv_truth(zx_get(accel_paths(), path))) {
    api_accel_map_add_entry(path, 0, 0);
  }
  Value e = zx_get(accel_paths(), path);
  if (zxv_truth(e)) {
    accel_connect(group, metric(e, zx("key")), metric(e, zx("mods")), 1, closure, path);
  }
}

static void api_accel_map_lock_path(Value path) {
  if (!zxv_truth(zx_get(accel_paths(), path))) {
    api_accel_map_add_entry(path, 0, 0);
  }
  Value e = zx_get(accel_paths(), path);
  if (zxv_truth(e)) {
    api_accel_group_lock(e);
  }
}

static void api_accel_map_unlock_path(Value path) {
  Value e = zx_get(accel_paths(), path);
  if (zxv_truth(e)) {
    api_accel_group_unlock(e);
  }
}

static Value api_accel_map_change_entry(Value path, double key, double mods,
                                        Value replace) {
  Value e = zx_get(accel_paths(), path);
  if (!zxv_truth(e)) {
    api_accel_map_add_entry(path, 0, 0);
    e = zx_get(accel_paths(), path);
  }
  if (!zxv_truth(e) || zxv_truth(api_accel_group_get_is_locked(e))) {
    return zx_bool(0);
  }
  if (!key) {
    mods = 0;
  }
  if (accel_matches(e, key, mods)) {
    zx_set(e, "changed", 1);
    return zx_bool(0);
  }
  // Only connected accelerators in the same scope compete for a key.
  Value list = accel_connections(), conflicts = zx_array();
  for (int i = 0; i < zxv_length(list); i++) {
    Value link = zx_get(list, i);
    if (!zx_equal(zx_get(link, "path"), path)) {
      continue;
    }
    Value group = zx_get(link, "group");
    if (zxv_truth(api_accel_group_get_is_locked(group))) {
      return zx_bool(0);
    }
    if (!key) {
      continue;
    }
    Value matches = api_accel_group_query(group, key, mods);
    for (int j = 0; j < zxv_length(matches); j++) {
      Value other = zx_get(matches, j), p = zx_get(other, "path");
      if (zx_equal(p, path)) {
        continue;
      }
      if (!zxv_truth(replace) || !zxv_truth(p) ||
          zxv_truth(api_accel_group_get_is_locked(zx_get(accel_paths(), p)))) {
        return zx_bool(0);
      }
      if (zxv_index(conflicts, p, 0) < 0) {
        zxv_append(conflicts, p);
      }
    }
  }
  for (int i = 0; i < zxv_length(conflicts); i++) {
    Value p = zx_get(conflicts, i), old = zx_get(accel_paths(), p);
    zx_set(old, "changed", 1);
    accel_map_update(p, old, 0, 0);
  }
  zx_set(e, "changed", 1);
  accel_map_update(path, e, key, mods);
  return zx_bool(1);
}

static void api_accel_map_add_filter(Value pattern) {
  member_add(api_accel_map_get(), zx("filters"), pattern);
}

static int accel_filtered(Value path) {
  Value filters = member_list(api_accel_map_get(), zx("filters"));
  for (int i = 0; i < zxv_length(filters); i++) {
    if (chooser_glob(zx_get(filters, i), path)) {
      return 1;
    }
  }
  return 0;
}

static int accel_changed(Value e) {
  return !accel_matches(e, metric(e, zx("defaultKey")), metric(e, zx("defaultMods")));
}

static void accel_foreach(Value data, Value fn, int filtered) {
  Value paths = accel_paths(), keys = zxv_property_keys(paths);
  for (int i = 0; i < zxv_length(keys); i++) {
    Value path = zx_get(keys, i), e = zx_get(paths, path);
    if (!filtered || !accel_filtered(path)) {
      zx_call(fn, data, path, zx_get(e, "key"), zx_get(e, "mods"),
              zx_bool(accel_changed(e)));
    }
  }
}

static void api_accel_map_foreach(Value data, Value fn) {
  accel_foreach(data, fn, 1);
}

static void api_accel_map_foreach_unfiltered(Value data, Value fn) {
  accel_foreach(data, fn, 0);
}

static Value api_accel_label_get_accel(Value label) {
  return control_get(label, zx("manualAccel"), accel_key(0, 0, 0));
}

static Value api_accel_label_refetch(Value label) {
  Value e = api_accel_label_get_accel(label), closure = zx_get(label, "accelClosure");
  Value target = api_accel_label_get_accel_widget(label);
  if (!metric(e, zx("key")) && (zxv_truth(closure) || zxv_truth(target))) {
    Value list = accel_connections();
    for (int i = 0; i < zxv_length(list); i++) {
      Value link = zx_get(list, i);
      Value current = zx_get(link, "closure");
      if ((zxv_truth(closure) ? zx_equal(current, closure)
                              : zx_equal(zx_get(current, "accelWidget"), target)) &&
          ((int)metric(link, zx("flags")) & 1)) {
        e = link;
        break;
      }
    }
  }
  Value text = api_accelerator_get_label(metric(e, zx("key")), metric(e, zx("mods")));
  if (!zx_equal(zx_get(label, "accelText"), text)) {
    zx_set(label, "accelText", text);
    invalidate_paint(label);
  }
  return zx_bool(0);
}

static void api_accel_label_set_accel(Value label, double key, double mods) {
  zx_set(label, "manualAccel", accel_key(key, mods, 0));
  api_accel_label_refetch(label);
}

static void api_accel_label_set_accel_closure(Value label, Value closure) {
  zx_set(label, "accelClosure", closure);
  api_accel_label_refetch(label);
}

static void accel_measure_label(Value label) {
  api_accel_label_refetch(label);
  Value text = zx_get(label, "accelText");
  zx_set(label, "accelStringWidth", leaf_size(zx_props("text", text), 0));
}

static double api_accel_label_get_accel_width(Value label) {
  double width = metric(label, zx("accelStringWidth"));
  return width ? width + 3 : 0;
}

// GTK accel maps are lists of (gtk_accel_path "path" "accelerator") forms.
// Semicolons comment out defaults, so loading does not override new defaults.
static char *accel_space(char *p) {
  while (*p) {
    if (*p == ';') {
      while (*p && *p != '\n') {
        p++;
      }
    } else if (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') {
      p++;
    } else {
      break;
    }
  }
  return p;
}

static char *accel_quoted(char *p, Value *result) {
  p = accel_space(p);
  if (*p != '"') {
    return NULL;
  }
  char *start = ++p, *out = p;
  while (*p && *p != '"') {
    if (*p == '\\' && p[1]) {
      p++;
      *out++ = *p == 'n' ? '\n' : *p == 'r' ? '\r' : *p == 't' ? '\t' : *p;
    } else {
      *out++ = *p;
    }
    p++;
  }
  if (!*p) {
    return NULL;
  }
  *out = 0;
  *result = zxv_string(start);
  return p + 1;
}

static void accel_scan(char *p) {
  while (*(p = accel_space(p))) {
    if (!strncmp(p, "(gtk_accel_path", 15)) {
      Value path, text;
      char *q = accel_quoted(p + 15, &path);
      if (q) {
        q = accel_quoted(q, &text);
      }
      if (q && *(q = accel_space(q)) == ')') {
        Value a = api_accelerator_parse(text);
        api_accel_map_change_entry(path, metric(a, zx("key")), metric(a, zx("mods")),
                                   zx_bool(1));
        p = q + 1;
        continue;
      }
    }
    while (*p && *p != '\n') {
      p++;
    }
  }
}

static void api_accel_map_load_scanner(Value scanner) {
  Value text = zxv_is_string(scanner) ? scanner : zx_get(scanner, "text");
  if (!zxv_is_string(text)) {
    return;
  }
  char *s = zxv_utf8(text);
  accel_scan(s);
  free(s);
}

#include <unistd.h>
#include <fcntl.h>

static void accel_putc(int c, int fd) {
  char byte = c;
  write(fd, &byte, 1);
}

static void accel_puts(const char *s, int fd) {
  int left = strlen(s);
  while (left) {
    int n = write(fd, s, left);
    if (n <= 0) {
      return;
    }
    s += n;
    left -= n;
  }
}

static void accel_write_string(int f, Value value) {
  char *s = zxv_utf8(value);
  accel_putc('"', f);
  for (int i = 0; s[i]; i++) {
    int c = (unsigned char)s[i];
    if (c == '"' || c == '\\' || c == '\n' || c == '\t' || c == '\r') {
      accel_putc('\\', f);
      c = c == '\n' ? 'n' : c == '\t' ? 't' : c == '\r' ? 'r' : c;
    }
    accel_putc(c, f);
  }
  accel_putc('"', f);
  free(s);
}

static void accel_stream(int f, int save) {
  if (f < 0) {
    return;
  }
  if (save) {
    Value paths = accel_paths(), keys = zxv_property_keys(paths);
    accel_puts("; GTK+ Accels\n\n", f);
    for (int i = 0; i < zxv_length(keys); i++) {
      Value path = zx_get(keys, i), e = zx_get(paths, path);
      if (accel_filtered(path)) {
        continue;
      }
      if (!accel_changed(e)) {
        accel_puts("; ", f);
      }
      accel_puts("(gtk_accel_path ", f);
      accel_write_string(f, path);
      accel_putc(' ', f);
      accel_write_string(
          f, api_accelerator_name(metric(e, zx("key")), metric(e, zx("mods"))));
      accel_puts(")\n", f);
    }
  } else {
    int capacity = 1024, n = 0;
    char *s = malloc(capacity);
    while (s) {
      if (n + 1 == capacity) {
        char *next = capacity < 1073741824 ? realloc(s, capacity * 2) : NULL;
        if (!next) {
          free(s);
          s = NULL;
          break;
        }
        s = next;
        capacity *= 2;
      }
      int count = read(f, s + n, capacity - n - 1);
      if (count <= 0) {
        break;
      }
      n += count;
    }
    if (s) {
      s[n] = 0;
      accel_scan(s);
      free(s);
    }
  }
}

static void accel_file(Value path, int save) {
  char *s = zxv_utf8(path);
  int f = save ? open(s, O_CREAT | O_TRUNC | O_WRONLY, 0600) : open(s, O_RDONLY);
  free(s);
  if (f >= 0) {
    accel_stream(f, save);
    close(f);
  }
}

static void api_accel_map_load(Value path) {
  accel_file(path, 0);
}

static void api_accel_map_save(Value path) {
  accel_file(path, 1);
}

static void api_accel_map_load_fd(double fd) {
  accel_stream(fd, 0);
}

static void api_accel_map_save_fd(double fd) {
  accel_stream(fd, 1);
}

static void api_widget_add_accelerator(Value widget, Value signal, Value group,
                                       double key, double mods, double flags) {
  if (!key) {
    return;
  }
  Value closure = zx_props("accelWidget", widget, "signal", signal);
  api_accel_group_connect(group, key, mods, (int)flags | 2, closure);
  emit_signal(widget, zx("accel-closures-changed"));
}

static Value api_widget_list_accel_closures(Value widget) {
  Value result = zx_array(), list = accel_connections();
  for (int i = 0; i < zxv_length(list); i++) {
    Value c = zx_get(zx_get(list, i), "closure");
    if (zx_equal(zx_get(c, "accelWidget"), widget)) {
      zxv_append(result, c);
    }
  }
  return result;
}

static Value api_widget_remove_accelerator(Value widget, Value group, double key,
                                           double mods) {
  Value entries = api_accel_group_query(group, key, mods);
  for (int i = 0; i < zxv_length(entries); i++) {
    Value c = zx_get(zx_get(entries, i), "closure");
    if (zx_equal(zx_get(c, "accelWidget"), widget)) {
      api_accel_group_disconnect(group, c);
      emit_signal(widget, zx("accel-closures-changed"));
      return zx_bool(1);
    }
  }
  return zx_bool(0);
}

// Binding sets identify actions by signal name. Like the signal adapter, ZX
// passes argument values directly, without a native GType/varargs boundary.
static Value api_binding_set_find(Value name) {
  return control_get(record_field(environment(), zx("bindingSets")), name, zx_null());
}

static Value api_binding_set_new(Value name) {
  Value set = zx_props("name", name, "entries", zx_object());
  zx_set(record_field(environment(), zx("bindingSets")), name, set);
  return set;
}

static Value binding_slot(Value set, double key, double mods) {
  return zx_get(zx_get(set, "entries"), api_accelerator_name(key, mods));
}

static void api_binding_entry_remove(Value set, double key, double mods) {
  zx_set(zx_get(set, "entries"), api_accelerator_name(key, mods), zxv_undefined());
}

static void api_binding_entry_skip(Value set, double key, double mods) {
  zx_set(zx_get(set, "entries"), api_accelerator_name(key, mods), zx_array());
}

static void api_binding_entry_add_signall(Value set, double key, double mods,
                                          Value signal, Value args) {
  Value slot = binding_slot(set, key, mods);
  if (!zxv_truth(slot)) {
    api_binding_entry_skip(set, key, mods);
    slot = binding_slot(set, key, mods);
  }
  zxv_append(
      slot, zx_props("signal", signal, "args", zxv_is_array(args) ? args : zx_array()));
}

static void api_binding_entry_add_signal(Value set, double key, double mods,
                                         Value signal, Value args) {
  api_binding_entry_add_signall(set, key, mods, signal, args);
}

static Value api_binding_set_by_class(Value cls) {
  Value name = zxv_is_string(cls) ? cls : zx_get(cls, "gtkClass");
  if (!zxv_is_string(name)) {
    return zx_null();
  }
  Value set = api_binding_set_find(name);
  if (zxv_truth(set)) {
    return set;
  }
  set = api_binding_set_new(name);
  if (zx_equal(name, "GtkEntry")) {
    api_binding_entry_add_signall(set, 0xff0d, 0, zx("activate"), zx_null());
    api_binding_entry_add_signall(set, 0xff8d, 0, zx("activate"), zx_null());
    api_binding_entry_add_signall(set, 0xfe34, 0, zx("activate"), zx_null());
    api_binding_entry_add_signall(set, 0xff08, 0, zx("backspace"), zx_null());
    api_binding_entry_add_signall(set, 0xffff, 0, zx("delete-from-cursor"),
                                  zx_list(0, 1));
    for (int shift = 0; shift <= 1; shift++) {
      api_binding_entry_add_signall(set, 0xff51, shift, zx("move-cursor"),
                                    zx_list(1, -1, zx_bool(shift)));
      api_binding_entry_add_signall(set, 0xff53, shift, zx("move-cursor"),
                                    zx_list(1, 1, zx_bool(shift)));
      api_binding_entry_add_signall(set, 0xff50, shift, zx("move-cursor"),
                                    zx_list(4, -1, zx_bool(shift)));
      api_binding_entry_add_signall(set, 0xff57, shift, zx("move-cursor"),
                                    zx_list(4, 1, zx_bool(shift)));
    }
  }
  return set;
}

static int binding_action(Value object, Value action) {
  Value signal = zx_get(action, "signal"), args = zx_get(action, "args");
  int n = zxv_length(args);
  if (zx_equal(signal, "activate")) {
    return zxv_truth(activate(object));
  }
  if (zx_equal(signal, "clicked") && zxv_truth(zx_get(object, "button"))) {
    click(object);
    return 1;
  }
  if (n > 3) {
    return 0;
  }
  if (zxv_truth(zx_get(object, "entry"))) {
    int pos = api_editable_get_position(object),
        len = api_entry_get_text_length(object);
    if (zx_equal(signal, "move-cursor") && n == 3) {
      int count = zx_number(zx_get(args, 1));
      int end = zx_number(zx_get(args, 0)) == 4 ? (count < 0 ? 0 : len)
                                                : clamp(pos + count, 0, len);
      api_editable_select_region(
          object,
          zxv_truth(zx_get(args, 2)) ? metric(object, zx("selectionAnchor")) : end,
          end);
    } else if (zx_equal(signal, "backspace") ||
               zx_equal(signal, "delete-from-cursor")) {
      if (zxv_truth(api_editable_get_selection_bounds(object))) {
        api_editable_delete_selection(object);
      } else {
        int start = pos - (zx_equal(signal, "backspace") ? 1 : 0);
        if (start >= 0 && start < len) {
          api_editable_delete_text(object, start, start + 1);
          api_editable_select_region(object, start, start);
        }
      }
    } else if (zx_equal(signal, "insert-at-cursor") && n == 1) {
      int end = api_editable_insert_text(object, zx_get(args, 0), -1, pos);
      api_editable_select_region(object, end, end);
    } else if (!zx_equal(signal, "copy-clipboard") &&
               !zx_equal(signal, "cut-clipboard") &&
               !zx_equal(signal, "paste-clipboard")) {
      return 0;
    }
  } else {
    Value handlers = member_list(object, zx("handlers"));
    int found = 0;
    for (int i = 0; i < zxv_length(handlers); i++) {
      if (zx_equal(zx_get(zx_get(handlers, i), "name"), signal)) {
        found = 1;
      }
    }
    if (!found) {
      return 0;
    }
  }
  dispatch(object, signal, n, zx_get(args, 0), zx_get(args, 1), zx_get(args, 2));
  return 1;
}

static Value api_binding_set_activate(Value set, double key, double mods,
                                      Value object) {
  Value slot = binding_slot(set, key, mods);
  if (!zxv_truth(slot)) {
    return zx_bool(0);
  }
  Value actions = zxv_range(slot, 0, zxv_length(slot));
  int handled = 0;
  for (int i = 0; i < zxv_length(actions); i++) {
    handled |= binding_action(object, zx_get(actions, i));
  }
  return zx_bool(handled);
}

static Value api_bindings_activate(Value object, double key, double mods) {
  Value set = api_binding_set_by_class(object);
  return zxv_truth(set) ? api_binding_set_activate(set, key, mods, object) : zx_bool(0);
}

static Value api_bindings_activate_event(Value object, Value event) {
  unsigned mods = (unsigned)metric(event, zx("state")) &
                  (unsigned)api_accelerator_get_default_mod_mask();
  if (metric(event, zx("type")) == 9) {
    mods |= 1u << 30;
  }
  return api_bindings_activate(object, metric(event, zx("keyval")), mods);
}

// GTK 3 retains the deprecated RC path API, but does not use these patterns
// in key matching (Gtk-3.0.gir, gtk_binding_set_add_path).
static void api_binding_set_add_path(Value set, double type, Value pattern,
                                     double priority) {
  Value paths = member_list(set, zx("paths"));
  for (int i = 0; i < zxv_length(paths); i++) {
    Value p = zx_get(paths, i);
    if (metric(p, zx("type")) == type && zx_equal(zx_get(p, "pattern"), pattern)) {
      zx_set(p, "priority", larger(metric(p, zx("priority")), priority));
      return;
    }
  }
  zxv_append(paths, zx_props("type", type, "pattern", pattern, "priority", priority));
}

// Return the expected GTokenType on malformed GTK binding descriptions.
static int binding_parse(Value set, char *p) {
  p = accel_space(p);
  int unbind = !strncmp(p, "unbind", 6);
  if (!unbind && strncmp(p, "bind", 4)) {
    return 266;
  }
  Value text;
  p = accel_quoted(p + (unbind ? 6 : 4), &text);
  if (!p) {
    return 264;
  }
  Value accel = api_accelerator_parse(text);
  double key = metric(accel, zx("key")), mods = metric(accel, zx("mods"));
  if (!key) {
    return 264;
  }
  if (unbind) {
    api_binding_entry_skip(set, key, mods);
    return 256;
  }
  p = accel_space(p);
  if (*p != '{') {
    return '{';
  }
  p = accel_space(p + 1);
  Value actions = zx_array();
  while (*p != '}') {
    Value signal, args = zx_array();
    p = accel_quoted(p, &signal);
    if (!p) {
      return 264;
    }
    p = accel_space(p);
    if (*p != '(') {
      return '(';
    }
    p = accel_space(p + 1);
    while (*p != ')') {
      Value arg;
      if (*p == '"') {
        p = accel_quoted(p, &arg);
        if (!p) {
          return 264;
        }
      } else {
        char *start = p;
        while (*p && *p != ',' && *p != ')' && *p != ' ' && *p != '\n' && *p != '\t') {
          p++;
        }
        if (p == start) {
          return ')';
        }
        char end = *p;
        *p = 0;
        arg = zxv_string(start);
        if ((*start >= '0' && *start <= '9') || *start == '-') {
          arg = zx(zx_number(arg));
        } else if (zx_equal(arg, "true") || zx_equal(arg, "false")) {
          arg = zx_bool(zx_equal(arg, "true"));
        }
        *p = end;
      }
      zxv_append(args, arg);
      p = accel_space(p);
      if (*p == ',') {
        p = accel_space(p + 1);
      } else if (*p != ')') {
        return ')';
      }
    }
    zxv_append(actions, zx_props("signal", signal, "args", args));
    p = accel_space(p + 1);
  }
  zx_set(zx_get(set, "entries"), api_accelerator_name(key, mods), actions);
  return 256;
}

static double api_binding_entry_add_signal_from_string(Value set, Value description) {
  char *s = zxv_utf8(description);
  int token = binding_parse(set, s);
  free(s);
  return token;
}
