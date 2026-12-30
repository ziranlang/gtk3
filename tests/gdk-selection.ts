import * as g from "ziran/gtk3/gdk";
import { print } from "ziran";

export function main() {
  const d = g.gdk_display_open({ width: 1280, height: 720, scale_factor: 1 });
  g.gdk_display_manager_set_default_display(g.gdk_display_manager_get(), d);
  const a = { width: 50, height: 40, window_type: 1, event_mask: 0 },
    w = g.gdk_window_new(null, a, 0),
    r = g.gdk_window_new(null, a, 0);
  const p = g.gdk_atom_intern("ZX_TEST", true),
    u = g.gdk_atom_intern_static_string("UTF8_STRING"),
    s = g.GDK_SELECTION_CLIPBOARD,
    t = g.GDK_TARGET_STRING;
  print(
    [
      g.gdk_atom_name(0),
      g.gdk_atom_name(s),
      g.gdk_atom_name(p),
      +(p === g.gdk_atom_intern_static_string("ZX_TEST"))
    ].join(" ")
  );
  g.gdk_property_change(r, p, t, 8, 0, [98, 99, 100, 101], 4);
  g.gdk_property_change(r, p, t, 8, 1, [97], 1);
  g.gdk_property_change(r, p, t, 8, 2, [102, 103], 2);
  for (let i = 0; i < 2; i++) {
    const v = g.gdk_property_get(r, p, t, i, 1, 1);
    let word = "";
    for (const b of v.data) {
      word += String.fromCharCode(b);
    }
    print(
      [
        g.gdk_atom_name(v.actual_property_type),
        v.actual_format,
        v.actual_length,
        word
      ].join(" ")
    );
  }
  print(+!!g.gdk_property_get(r, p, t, 0, 20, 0));
  for (const f of [16, 32]) {
    g.gdk_property_change(r, p, 19, f, 0, f === 16 ? [65535, 123] : [123456, 777], 2);
    const v = g.gdk_property_get(r, p, 0, 0, 16, true);
    print([v.actual_format, v.actual_length, v.data[0]].join(" "));
  }
  const str = g.gdk_utf8_to_string_target("A\x01\tB\r\nC\ré€😀");
  let codes = "";
  for (let i = 0; i < str.length; i++) {
    codes += str.charCodeAt(i) + " ";
  }
  print(codes + ".");
  const bytes = [65, 0, 0, 195, 169, 0, 66];
  for (const enc of [t, u]) {
    print(
      "[" +
        g.gdk_text_property_to_utf8_list_for_display(d, enc, 8, bytes, 7).join("][") +
        "]"
    );
  }
  g.gdk_selection_owner_set_for_display(d, w, s, 0, true);
  print(+(g.gdk_selection_owner_get(s) === w));
  g.gdk_selection_convert(r, s, u, 0);
  const e = g.gdk_display_get_event(d);
  print(
    [+(e.window === w), +(e.requestor === r), g.gdk_atom_name(e.property)].join(" ")
  );
  g.gdk_property_change(r, e.property, u, 8, 0, bytes, 7);
  g.gdk_selection_send_notify_for_display(d, r, s, u, e.property, 0);
  const notify = g.gdk_display_get_event(d),
    result = g.gdk_selection_property_get(r);
  print(
    [
      +(notify.window === r),
      g.gdk_atom_name(result.type),
      result.format,
      result.length,
      result.data[6]
    ].join(" ")
  );
  g.gdk_property_delete(r, notify.property);
  g.gdk_selection_owner_set(null, s, 0, false);
  print(+(g.gdk_selection_owner_get_for_display(d, s) === null));
  g.gdk_selection_convert(r, s, p, 0);
  print(g.gdk_atom_name(g.gdk_display_get_event(d).property));
  g.gdk_selection_send_notify(r, s, u, 0, 0);
  print(g.gdk_atom_name(g.gdk_display_get_event(d).property));
}
