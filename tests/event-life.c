#include <gdk/gdk.h>
#include <stdio.h>

static int trace;

static void destroy(gpointer data) {
  trace = trace * 10 + GPOINTER_TO_INT(data);
}

static void receive(GdkEvent *event, gpointer data) {
  if (event->type == GDK_BUTTON_RELEASE) {
    trace = trace * 100 + 10 * GPOINTER_TO_INT(data) + event->button.button;
  }
}

static void check_handler(void) {
  GdkEvent *event = gdk_event_new(GDK_BUTTON_RELEASE);
  event->any.window = g_object_ref(gdk_get_default_root_window());
  gdk_event_set_device(event, gdk_seat_get_pointer(gdk_display_get_default_seat(
                                  gdk_display_get_default())));
  gdk_event_handler_set(receive, GINT_TO_POINTER(1), destroy);
  event->button.button = 3;
  gdk_event_put(event);
  gdk_event_free(event);
  gdk_event_handler_set(receive, GINT_TO_POINTER(2), destroy);
  g_assert_cmpint(trace, ==, 1);
  for (int i = 0; i < 50 && trace == 1; i++) {
    g_main_context_iteration(NULL, FALSE);
  }
  g_assert_cmpint(trace, ==, 123);
  gdk_event_handler_set(NULL, NULL, NULL);
  g_assert_cmpint(trace, ==, 1232);
  printf("let trace=0;const destroy=(n:any)=>{trace=trace*10+n;};"
         "const receive=(e:any,n:any)=>{trace=trace*100+10*n+e.button;};"
         "g.gdk_event_handler_set(receive,1,destroy);"
         "const release=g.gdk_event_new(7);release.button=3;"
         "g.gdk_event_put(release);g.gdk_event_free(release);"
         "g.gdk_event_handler_set(receive,2,destroy);"
         "if(trace!==1||!g.gtk3_dispatch_event()||g.gtk3_dispatch_event())"
         "throw new Error('handler dispatch');"
         "g.gdk_event_handler_set(null,null,null);"
         "if(Number(trace)!==%d)throw new Error('handler trace '+trace);\n",
         trace);
  puts("const nested=g.gdk_event_new(7);nested.button=4;g.gdk_event_put(nested);"
       "nested.button=5;g.gdk_event_put(nested);let order=0;"
       "g.gdk_event_handler_set((item:any)=>{order=order*10+item.button;"
       "if(item.button===4){g.gtk3_dispatch_event();order=order*10+item.button;}"
       "},null,null);g.gtk3_dispatch_event();g.gdk_event_handler_set(null,null,null);"
       "if(order!==454||g.gdk_events_pending())throw new Error('nested dispatch');");
}

int main(int argc, char **argv) {
  gdk_init(&argc, &argv);
  puts("import * as g from 'ziran/gtk3/gdk';import { print } from 'ziran'; export "
       "function main():void {const cases=[");
  int types[] = {
      GDK_MOTION_NOTIFY,  GDK_BUTTON_PRESS, GDK_2BUTTON_PRESS,  GDK_3BUTTON_PRESS,
      GDK_BUTTON_RELEASE, GDK_KEY_PRESS,    GDK_ENTER_NOTIFY,   GDK_LEAVE_NOTIFY,
      GDK_CONFIGURE,      GDK_SCROLL,       GDK_TOUCH_BEGIN,    GDK_TOUCH_UPDATE,
      GDK_TOUCH_END,      GDK_TOUCH_CANCEL, GDK_TOUCHPAD_SWIPE, GDK_TOUCHPAD_PINCH};
  for (unsigned i = 0; i < G_N_ELEMENTS(types); i++) {
    GdkEvent *e = gdk_event_new(types[i]);
    gdk_event_set_device(e, gdk_seat_get_pointer(gdk_display_get_default_seat(
                                gdk_display_get_default())));
    double x = 0, y = 0;
    gboolean ax = gdk_event_get_axis(e, GDK_AXIS_X, &x),
             ay = gdk_event_get_axis(e, GDK_AXIS_Y, &y);
    printf("[%d,%d,%d,%d,%d],\n", types[i], ax, ay, gdk_event_get_pointer_emulated(e),
           gdk_event_get_scancode(e));
    gdk_event_free(e);
  }
  puts("];const menus=[");
  int states[] = {0,
                  GDK_SHIFT_MASK,
                  GDK_CONTROL_MASK,
                  GDK_MOD1_MASK,
                  GDK_BUTTON1_MASK,
                  GDK_BUTTON2_MASK,
                  GDK_BUTTON3_MASK,
                  GDK_BUTTON4_MASK,
                  GDK_BUTTON5_MASK};
  for (int t = GDK_BUTTON_PRESS; t <= GDK_BUTTON_RELEASE; t++) {
    for (int b = 1; b <= 3; b++) {
      for (unsigned i = 0; i < G_N_ELEMENTS(states); i++) {
        GdkEvent *e = gdk_event_new(t);
        e->any.window = g_object_ref(gdk_get_default_root_window());
        e->button.button = b;
        e->button.state = states[i];
        printf("[%d,%d,%d,%d],\n", t, b, states[i], gdk_event_triggers_context_menu(e));
        gdk_event_free(e);
      }
    }
  }
  puts("];for(const c of cases){const e=g.gdk_event_new(c[0]);const "
       "a=[e.type,g.gdk_event_get_axis(e,1)===null?0:1,g.gdk_event_get_axis(e,2)==="
       "null?0:1,g.gdk_event_get_pointer_emulated(e)?1:0,g.gdk_event_get_scancode(e)];"
       "if(JSON.stringify(a)!==JSON.stringify(c))throw new "
       "Error(JSON.stringify([c,a]));g.gdk_event_free(e);}\n"
       "for(const m of menus){const "
       "e=g.gdk_event_new(m[0]);e.button=m[1];e.state=m[2];if((g.gdk_event_triggers_"
       "context_menu(e)?1:0)!==m[3])throw new "
       "Error(JSON.stringify(m));g.gdk_event_free(e);}");
  while (gdk_events_pending()) {
    GdkEvent *event = gdk_event_get();
    if (event) {
      gdk_event_free(event);
    }
  }
  GdkEvent *e = gdk_event_new(GDK_BUTTON_PRESS);
  e->any.window = g_object_ref(gdk_get_default_root_window());
  e->button.x = 5;
  e->button.y = 9;
  e->button.button = 3;
  gdk_event_put(e);
  e->button.x = 8;
  gdk_event_put(e);
  gdk_event_free(e);
  GdkEvent *peek = gdk_event_peek();
  g_assert_nonnull(peek);
  peek->button.x = 42;
  gdk_event_free(peek);
  puts("const e=g.gdk_event_new(4); e.x=5;e.y=9;e.button=3;g.gdk_event_put(e); "
       "e.x=8;g.gdk_event_put(e);g.gdk_event_free(e);const "
       "peek=g.gdk_event_peek();peek.x=42;g.gdk_event_free(peek);");
  for (int i = 0; i < 2; i++) {
    GdkEvent *item = gdk_event_get();
    g_assert_nonnull(item);
    printf("if(!g.gdk_events_pending()||g.gdk_event_get().x!==%g)throw new "
           "Error('queue');\n",
           item->button.x);
    gdk_event_free(item);
  }
  check_handler();
  puts(
      "if(g.gdk_events_pending()||g.gdk_event_get()!==null||g.gdk_event_peek()!==null)"
      "throw new Error('drain');const "
      "d=g.gdk_display_open({width:640,height:480});const "
      "second=g.gdk_display_open({width:320,height:240});"
      "const "
      "input=g.gdk_event_new(4);input.axes=[10,20,0.5];g.gdk_event_set_device(input,{"
      "uses:[1,2,3]});"
      "g.gdk_event_put(input);input.axes[2]=0.75;g.gdk_display_put_event(second,input);"
      "if(g.gdk_event_get_axis(g.gdk_display_get_event(second),3)!==0.75||g.gdk_"
      "display_has_pending(second))throw new Error('display isolation');"
      "if(g.gdk_event_get_axis(g.gdk_display_get_event(d),3)!==0.5||g.gdk_events_"
      "pending())throw new Error('owned axes');print(cases.length+menus.length+5);}");
}
