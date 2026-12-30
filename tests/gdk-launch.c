#include <gdk/gdk.h>
#include <stdio.h>

static void describe(GdkAppLaunchContext *ctx, GAppInfo *app) {
  char *name = g_app_launch_context_get_display(G_APP_LAUNCH_CONTEXT(ctx), app, NULL);
  char *display = gdk_get_display();
  char *screen = gdk_screen_make_display_name(gdk_screen_get_default());
  printf("%d %d\n", g_strcmp0(name, display) == 0, g_strcmp0(name, screen) == 0);
  g_free(display);
  g_free(screen);
  g_free(name);
}

int main(int argc, char **argv) {
  gdk_init(&argc, &argv);
  GdkDisplay *d = gdk_display_get_default();
  char *display = gdk_get_display();
  printf("%d\n", g_strcmp0(display, gdk_display_get_name(d)) == 0);
  g_free(display);
  gdk_set_program_class("Mixed_Class");
  puts(gdk_get_program_class());
  gdk_set_program_class("Other");
  puts(gdk_get_program_class());
  gdk_set_show_events(TRUE);
  printf("%d\n", gdk_get_show_events());
  gdk_set_show_events(FALSE);
  printf("%d\n", gdk_get_show_events());
  gdk_set_double_click_time(517);
  GdkAppLaunchContext *c = gdk_app_launch_context_new();
  GAppInfo *app = g_app_info_create_from_commandline("true", "test", 0, NULL);
  describe(c, app);
  gdk_app_launch_context_set_display(c, d);
  describe(c, app);
  gdk_app_launch_context_set_screen(c, gdk_screen_get_default());
  gdk_app_launch_context_set_desktop(c, 3);
  gdk_app_launch_context_set_timestamp(c, 3145);
  GIcon *icon = g_themed_icon_new("edit-copy");
  gdk_app_launch_context_set_icon(c, icon);
  gdk_app_launch_context_set_icon_name(c, "edit-paste");
  describe(c, app);
  g_object_unref(icon);
  g_object_unref(c);
  g_object_unref(app);
}
