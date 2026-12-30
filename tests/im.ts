import { write_compose } from "./im-fixture.c";
import * as g from "ziran/gtk3/view";
import { print } from "ziran";

function press(c: any, keyval: number, state: number, type = 8) {
  const handled = g.gtk_im_context_filter_keypress(c, { type, keyval, state });
  const p = g.gtk_im_context_get_preedit_string(c);
  print(
    [
      handled ? 1 : 0,
      p.str,
      p.cursor_pos,
      p.attrs.length ? p.attrs[0].end_index : 0
    ].join("|")
  );
}

function phase(c: any, data: string) {
  print(data);
}

export function main() {
  const c = g.gtk_im_context_simple_new();
  g.gtk_im_context_set_client_window(c, {});
  g.gtk_im_context_focus_in(c);
  g.gtk_im_context_set_cursor_location(c, { x: 1, y: 2, width: 3, height: 4 });
  g.gtk_im_context_set_use_preedit(c, false);
  g.g_signal_connect(c, "commit", (c: any, s: string) => print("commit " + s), null);
  g.g_signal_connect(c, "preedit-start", phase, "start");
  g.g_signal_connect(c, "preedit-changed", phase, "change");
  g.g_signal_connect(c, "preedit-end", phase, "end");
  g.gtk_im_context_set_surrounding(c, "absent", -1, 0);
  print(g.gtk_im_context_get_surrounding(c) ? 1 : 0);
  g.g_signal_connect(
    c,
    "retrieve-surrounding",
    (ctx: any) => {
      g.gtk_im_context_set_surrounding(ctx, "aé中b", 6, 3);
      return true;
    },
    null
  );
  g.g_signal_connect(
    c,
    "delete-surrounding",
    (ctx: any, off: number, n: number) => off === -2 && n === 3,
    null
  );
  const s = g.gtk_im_context_get_surrounding(c);
  print(
    [
      s.text,
      s.cursor_index,
      g.gtk_im_context_delete_surrounding(c, -2, 3) ? 1 : 0,
      g.gtk_im_context_delete_surrounding(c, 1, 1) ? 1 : 0
    ].join("|")
  );
  press(c, 97, 0);
  press(c, 97, 4);
  press(c, 0xff0d, 0);
  press(c, 97, 0, 9);
  press(c, 0xfe51, 0);
  press(c, 101, 0);
  press(c, 0xff20, 0);
  press(c, 111, 0);
  press(c, 99, 0);
  press(c, 0xfe50, 0);
  press(c, 0xff08, 0);
  press(c, 0xfe50, 0);
  g.gtk_im_context_reset(c);
  press(c, 85, 5);
  press(c, 52, 5);
  press(c, 49, 5);
  press(c, 32, 5);
  g.gtk_im_context_simple_add_table(c, [0xff20, 113, 122, 1, 0xf642], 3, 1);
  write_compose();
  g.gtk_im_context_simple_add_compose_file(c, "im.compose");
  press(c, 0xff20, 0);
  press(c, 113, 0);
  press(c, 122, 0);
  press(c, 0xff20, 0);
  press(c, 113, 0);
  press(c, 113, 0);
  g.gtk_im_context_focus_out(c);
  g.gtk_im_context_set_client_window(c, null);
  const m = g.gtk_im_multicontext_new();
  print(g.gtk_im_multicontext_get_context_id(m));
  const menu = g.gtk_menu_new();
  g.gtk_im_multicontext_append_menuitems(m, menu);
  for (const item of g.gtk_container_get_children(menu)) {
    print(
      g.gtk_menu_item_get_label(item) +
        "|" +
        (g.gtk_check_menu_item_get_active(item) ? 1 : 0)
    );
  }
  const choices = g.gtk_container_get_children(menu);
  g.gtk_menu_item_activate(choices[1]);
  for (const item of choices) {
    print(g.gtk_check_menu_item_get_active(item) ? 1 : 0);
  }
  g.gtk_im_multicontext_set_context_id(m, "gtk-im-context-none");
  print(g.gtk_im_multicontext_get_context_id(m));
  press(m, 0xfe51, 0);
  print(g.gtk_im_multicontext_get_context_id(m));
  const entry = g.gtk_entry_new(),
    view = g.gtk_text_view_new();
  g.gtk_entry_set_text(entry, "abc");
  g.gtk_editable_select_region(entry, 1, 2);
  const e = { type: 8, keyval: 0xfe51, state: 0 };
  g.gtk_entry_im_context_filter_keypress(entry, e);
  g.gtk_text_view_im_context_filter_keypress(view, e);
  g.gtk_entry_reset_im_context(entry);
  e.keyval = 101;
  const a = g.gtk_entry_im_context_filter_keypress(entry, e),
    b = g.gtk_text_view_im_context_filter_keypress(view, e);
  g.gtk_text_view_reset_im_context(view);
  const buf = g.gtk_text_view_get_buffer(view);
  print(
    [
      a ? 1 : 0,
      g.gtk_entry_get_text(entry),
      b ? 1 : 0,
      g.gtk_text_buffer_get_text(
        buf,
        g.gtk_text_buffer_get_start_iter(buf),
        g.gtk_text_buffer_get_end_iter(buf),
        true
      )
    ].join("|")
  );
}
