import * as g from "ziran/gtk3/view";
import { print } from "ziran";

function dump(l: any) {
  const a = g.gtk_target_table_new_from_list(l);
  for (let i = 0; i < a.length; i++) {
    print([a[i].target, a[i].flags, a[i].info].join(" "));
  }
  g.gtk_target_table_free(a, a.length);
}

function describe(d: any) {
  if (!d) {
    print("missing");
    return;
  }
  print(
    [
      g.gtk_selection_data_get_data_type(d),
      g.gtk_selection_data_get_format(d),
      g.gtk_selection_data_get_length(d),
      g.gtk_selection_data_targets_include_text(d),
      g.gtk_selection_data_targets_include_image(d, 0),
      g.gtk_selection_data_targets_include_uri(d)
    ].join(" ")
  );
}

export function main() {
  const l = g.gtk_target_list_new(null, 0);
  g.gtk_target_list_add_text_targets(l, 7);
  g.gtk_target_list_add_uri_targets(l, 8);
  g.gtk_target_list_add_image_targets(l, 9, 1);
  g.gtk_target_list_add_image_targets(l, 10, 0);
  dump(l);
  g.gtk_target_list_unref(l);
  const w = g.gtk_label_new("x");
  g.gtk_drag_dest_set(w, 7, null, 0, 2);
  print(
    [
      g.gtk_drag_dest_get_target_list(w) ? 1 : 0,
      g.gtk_drag_check_threshold(w, 0, 0, 8, 8),
      g.gtk_drag_check_threshold(w, 0, 0, 9, 0)
    ].join(" ")
  );
  g.gtk_drag_dest_add_text_targets(w);
  g.gtk_drag_dest_add_uri_targets(w);
  dump(g.gtk_drag_dest_get_target_list(w));
  g.gtk_drag_dest_unset(w);
  const c = g.gtk_clipboard_get("CLIPBOARD");
  g.gtk_clipboard_set_text(c, "café\nx", -1);
  const a = g.gtk_clipboard_wait_for_targets(c);
  for (let i = 0; i < a.length; i++) {
    print(a[i]);
  }
  const names = [
    "TARGETS",
    "UTF8_STRING",
    "STRING",
    "TEXT",
    "COMPOUND_TEXT",
    "text/plain",
    "text/plain;charset=utf-8",
    "text/uri-list"
  ];
  for (let i = 0; i < names.length; i++) {
    const d = g.gtk_clipboard_wait_for_contents(c, names[i]);
    describe(d);
    if (d) {
      g.gtk_selection_data_free(d);
    }
  }
  g.gtk_clipboard_clear(c);
  print(g.gtk_clipboard_wait_is_text_available(c));
  const owner = {};
  const entries = [
    g.gtk_target_entry_new("text/uri-list", 0, 3),
    g.gtk_target_entry_new("UTF8_STRING", 0, 4)
  ];
  g.gtk_clipboard_set_with_owner(
    c,
    entries,
    2,
    (clip: any, d: any, info: number, o: any) => {
      print(["provide", info, g.gtk_clipboard_get_owner(clip) === o ? 1 : 0].join(" "));
      if (info === 3) {
        g.gtk_selection_data_set_uris(d, ["file:///tmp/a%20b", "https://ziran.run/"]);
      } else {
        g.gtk_selection_data_set_text(d, "héllo", 3);
      }
    },
    (clip: any, o: any) => {
      print("release " + (g.gtk_clipboard_get_owner(clip) === o ? 1 : 0));
    },
    owner
  );
  const advertised = g.gtk_clipboard_wait_for_targets(c);
  for (let i = 0; i < advertised.length; i++) {
    print(advertised[i]);
  }
  g.gtk_clipboard_request_text(
    c,
    (clip: any, s: string, data: any) => print(s + " " + (clip === data ? 1 : 0)),
    c
  );
  const d = g.gtk_clipboard_wait_for_contents(c, "text/uri-list");
  const copy = g.gtk_selection_data_copy(d);
  g.gtk_selection_data_free(d);
  describe(copy);
  const uris = g.gtk_selection_data_get_uris(copy);
  for (let i = 0; i < uris.length; i++) {
    print(uris[i]);
  }
  g.gtk_selection_data_free(copy);
  g.gtk_clipboard_set_text(c, "other", -1);
  g.gtk_clipboard_clear(c);
  const duplicates = g.gtk_target_list_new(entries, 2);
  g.gtk_target_list_add(duplicates, "UTF8_STRING", 4, 99);
  print(g.gtk_target_list_find(duplicates, "UTF8_STRING"));
  g.gtk_target_list_remove(duplicates, "UTF8_STRING");
  dump(duplicates);
  g.gtk_target_list_unref(duplicates);
  const button = g.gtk_button_new();
  g.gtk_drag_source_set(button, 256, entries, 2, 2);
  g.gtk_drag_source_add_uri_targets(button);
  dump(g.gtk_drag_source_get_target_list(button));
  g.gtk_drag_source_unset(button);
  g.gtk_clipboard_set_image(c, { width: 3, height: 2, src: "image" });
  const p = g.gtk_clipboard_wait_for_image(c);
  print([g.gtk_clipboard_wait_is_image_available(c), p.width, p.height].join(" "));
  g.gtk_clipboard_clear(c);
  const src = g.gtk_button_new(),
    dest = g.gtk_label_new("dest");
  const offered = [
      g.gtk_target_entry_new("UTF8_STRING", 0, 1),
      g.gtk_target_entry_new("text/uri-list", 0, 2)
    ],
    accepted = [
      g.gtk_target_entry_new("text/uri-list", 2, 3),
      g.gtk_target_entry_new("UTF8_STRING", 1, 4)
    ];
  g.gtk_drag_dest_set(dest, 0, accepted, 2, 2);
  g.gtk_drag_dest_set_track_motion(dest, 1);
  const list = g.gtk_target_list_new(offered, 2);
  const ctx = g.gtk_drag_begin_with_coordinates(src, list, 2, 1, null, 2, 3);
  print(
    [
      g.gtk_drag_dest_get_track_motion(dest),
      g.gtk_drag_get_source_widget(ctx) === src ? 1 : 0,
      g.gtk_drag_dest_find_target(dest, ctx, null)
    ].join(" ")
  );
  // Exercise the ZX in-image transfer after checking negotiation against GTK.
  let received = "";
  g.g_signal_connect(
    src,
    "drag-data-get",
    (w: any, context: any, data: any, info: number) => {
      if (info !== 1) {
        throw new Error("source info");
      }
      g.gtk_selection_data_set_text(data, "payload", -1);
    },
    null
  );
  g.g_signal_connect(
    dest,
    "drag-data-received",
    (w: any, context: any, x: number, y: number, data: any, info: number) => {
      received = info + " " + g.gtk_selection_data_get_text(data);
    },
    null
  );
  g.gtk_drag_get_data(dest, ctx, "UTF8_STRING", 0);
  if (received !== "4 payload") {
    throw new Error("drag data " + received);
  }
  g.gtk_drag_cancel(ctx);
  g.gtk_target_list_unref(list);
}
