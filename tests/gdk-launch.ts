import * as g from "ziran/gtk3/gdk";
import { print } from "ziran";

function describe(context: any) {
  const name = context.screen
    ? g.gdk_screen_make_display_name(context.screen)
    : g.gdk_display_get_name(context.display);
  print(
    [
      name === g.gdk_get_display() ? 1 : 0,
      name === g.gdk_screen_make_display_name(g.gdk_screen_get_default()) ? 1 : 0
    ].join(" ")
  );
}

export function main() {
  const display = g.gdk_display_open({ width: 1280, height: 1024 });
  print(g.gdk_get_display() === g.gdk_display_get_name(display) ? 1 : 0);
  g.gdk_set_program_class("Mixed_Class");
  print(g.gdk_get_program_class());
  g.gdk_set_program_class("Other");
  print(g.gdk_get_program_class());
  g.gdk_set_show_events(true);
  print(g.gdk_get_show_events() ? 1 : 0);
  g.gdk_set_show_events(false);
  print(g.gdk_get_show_events() ? 1 : 0);
  g.gdk_set_double_click_time(517);
  if (display.double_click_time !== 517) {
    throw new Error("double click time");
  }
  const c = g.gdk_app_launch_context_new();
  describe(c);
  g.gdk_app_launch_context_set_display(c, display);
  describe(c);
  g.gdk_app_launch_context_set_screen(c, g.gdk_screen_get_default());
  g.gdk_app_launch_context_set_desktop(c, 3);
  g.gdk_app_launch_context_set_timestamp(c, 3145);
  const icon = { name: "edit-copy" };
  g.gdk_app_launch_context_set_icon(c, icon);
  g.gdk_app_launch_context_set_icon_name(c, "edit-paste");
  describe(c);
  if (
    c.desktop !== 3 ||
    c.timestamp !== 3145 ||
    c.icon !== icon ||
    c.icon_name !== "edit-paste"
  ) {
    throw new Error("context state");
  }
  const other = g.gdk_display_get_app_launch_context(display);
  if (
    other.desktop !== -1 ||
    other.timestamp !== 0 ||
    other.screen !== null ||
    other.icon !== null
  ) {
    throw new Error("context isolation");
  }
}
