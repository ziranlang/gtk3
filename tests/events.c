#include <gdk/gdk.h>
#include <stdio.h>

// Probe the public event union instead of assuming all records have coordinates.
static void describe(int type, int direction) {
  GdkEvent e = {.type = type};
  if (type == GDK_MOTION_NOTIFY) {
    e.motion.time = 798;
    e.motion.state = 5;
    e.motion.x = 17;
    e.motion.y = 29;
    e.motion.x_root = 117;
    e.motion.y_root = 129;
  } else if (type >= GDK_BUTTON_PRESS && type <= GDK_BUTTON_RELEASE) {
    e.button.time = 798;
    e.button.state = 5;
    e.button.button = 3;
    e.button.x = 17;
    e.button.y = 29;
    e.button.x_root = 117;
    e.button.y_root = 129;
  } else if (type == GDK_KEY_PRESS || type == GDK_KEY_RELEASE) {
    e.key.time = 798;
    e.key.state = 5;
    e.key.hardware_keycode = 38;
    e.key.keyval = 65;
  } else if (type == GDK_ENTER_NOTIFY || type == GDK_LEAVE_NOTIFY) {
    e.crossing.time = 798;
    e.crossing.state = 5;
    e.crossing.x = 17;
    e.crossing.y = 29;
    e.crossing.x_root = 117;
    e.crossing.y_root = 129;
  } else if (type == GDK_CONFIGURE) {
    e.configure.x = 17;
    e.configure.y = 29;
  } else if (type == GDK_PROPERTY_NOTIFY) {
    e.property.time = 798;
  } else if (type >= GDK_SELECTION_CLEAR && type <= GDK_SELECTION_NOTIFY) {
    e.selection.time = 798;
  } else if (type == GDK_PROXIMITY_IN || type == GDK_PROXIMITY_OUT) {
    e.proximity.time = 798;
  } else if (type >= GDK_DRAG_ENTER && type <= GDK_DROP_FINISHED) {
    e.dnd.time = 798;
    e.dnd.x_root = 117;
    e.dnd.y_root = 129;
  } else if (type == GDK_SCROLL) {
    e.scroll.time = 798;
    e.scroll.state = 5;
    e.scroll.is_stop = 1;
    e.scroll.x = 17;
    e.scroll.y = 29;
    e.scroll.x_root = 117;
    e.scroll.y_root = 129;
    e.scroll.direction = direction;
    e.scroll.delta_x = -2.5;
    e.scroll.delta_y = 3.25;
  } else if (type == GDK_OWNER_CHANGE) {
    e.owner_change.time = 798;
  } else if (type >= GDK_TOUCH_BEGIN && type <= GDK_TOUCH_CANCEL) {
    e.touch.time = 798;
    e.touch.state = 5;
    e.touch.x = 17;
    e.touch.y = 29;
    e.touch.x_root = 117;
    e.touch.y_root = 129;
  } else if (type == GDK_TOUCHPAD_SWIPE) {
    e.touchpad_swipe.time = 798;
    e.touchpad_swipe.state = 5;
    e.touchpad_swipe.x = 17;
    e.touchpad_swipe.y = 29;
    e.touchpad_swipe.x_root = 117;
    e.touchpad_swipe.y_root = 129;
  } else if (type == GDK_TOUCHPAD_PINCH) {
    e.touchpad_pinch.time = 798;
    e.touchpad_pinch.state = 5;
    e.touchpad_pinch.x = 17;
    e.touchpad_pinch.y = 29;
    e.touchpad_pinch.x_root = 117;
    e.touchpad_pinch.y_root = 129;
  } else if (type == GDK_PAD_BUTTON_PRESS || type == GDK_PAD_BUTTON_RELEASE) {
    e.pad_button.time = 798;
    e.pad_button.button = 3;
  } else if (type == GDK_PAD_RING || type == GDK_PAD_STRIP) {
    e.pad_axis.time = 798;
  } else if (type == GDK_PAD_GROUP_MODE) {
    e.pad_group_mode.time = 798;
  }
  double x, y;
  guint button, count, key;
  guint16 code;
  GdkModifierType state;
  GdkScrollDirection dir;
  printf("[%d,%d,%u,", type, direction, gdk_event_get_time(&e));
  printf("%d,", gdk_event_get_state(&e, &state) ? (int)state : -1);
  if (gdk_event_get_coords(&e, &x, &y)) {
    printf("%g,%g,", x, y);
  } else {
    printf("-1,-1,");
  }
  if (gdk_event_get_root_coords(&e, &x, &y)) {
    printf("%g,%g,", x, y);
  } else {
    printf("-1,-1,");
  }
  printf("%d,", gdk_event_get_button(&e, &button) ? (int)button : -1);
  printf("%d,", gdk_event_get_click_count(&e, &count) ? (int)count : -1);
  printf("%d,", gdk_event_get_keyval(&e, &key) ? (int)key : -1);
  printf("%d,", gdk_event_get_keycode(&e, &code) ? (int)code : -1);
  printf("%d,", gdk_event_get_scroll_direction(&e, &dir) ? (int)dir : -1);
  if (gdk_event_get_scroll_deltas(&e, &x, &y)) {
    printf("%g,%g,", x, y);
  } else {
    printf("-1,-1,");
  }
  printf("%d],\n", type == GDK_SCROLL && gdk_event_is_scroll_stop_event(&e));
}

int main(void) {
  puts(
      "import * as g from 'ziran/gtk3/gdk'; import {print} from 'ziran';"
      "function n(v:any){return v===null?-1:v;} export function main(){ const cases=[");
  for (int i = GDK_NOTHING; i < GDK_EVENT_LAST; ++i) {
    if (i != 30) {
      describe(i, 0);
    }
  }
  for (int d = 1; d <= GDK_SCROLL_SMOOTH; ++d) {
    describe(GDK_SCROLL, d);
  }
  puts("];for(const c of cases){const "
       "e={type:c[0],direction:c[1],time:798,state:5,x:17,y:29,x_root:117,y_root:129,"
       "button:3,keyval:65,hardware_keycode:38,delta_x:-2.5,delta_y:3.25,is_stop:true,"
       "sequence:7,window:42};"
       "const "
       "a=g.gdk_event_get_coords(e),b=g.gdk_event_get_root_coords(e),d=g.gdk_event_get_"
       "scroll_deltas(e);"
       "const "
       "actual=[g.gdk_event_get_event_type(e),e.direction,g.gdk_event_get_time(e),n(g."
       "gdk_event_get_state(e)),a?a.x:-1,a?a.y:-1,b?b.x_root:-1,b?b.y_root:-1,n(g.gdk_"
       "event_get_button(e)),n(g.gdk_event_get_click_count(e)),n(g.gdk_event_get_"
       "keyval(e)),n(g.gdk_event_get_keycode(e)),n(g.gdk_event_get_scroll_direction(e))"
       ",d?d.delta_x:-1,d?d.delta_y:-1,g.gdk_event_is_scroll_stop_event(e)?1:0];"
       "if(JSON.stringify(c)!==JSON.stringify(actual)||g.gdk_event_get_window(e)!==42||"
       "n(g.gdk_event_get_event_sequence(e))!==(c[0]>=37&&c[0]<=40?7:-1))throw new "
       "Error(JSON.stringify([c,actual]));}const pairs=[");
  GdkEvent a = {.type = GDK_MOTION_NOTIFY}, b = {.type = GDK_BUTTON_PRESS};
  for (int x = -1; x <= 1; x++) {
    for (int y = -1; y <= 1; y++) {
      b.button.x = x * 3;
      b.button.y = y * 4;
      double cx, cy, d, angle;
      gdk_events_get_center(&a, &b, &cx, &cy);
      gdk_events_get_distance(&a, &b, &d);
      gdk_events_get_angle(&a, &b, &angle);
      printf("[%d,%d,%g,%g,%g,%.16g],\n", x * 3, y * 4, cx, cy, d, angle);
    }
  }
  puts("]; for(const p of pairs){const "
       "a={type:g.GDK_MOTION_NOTIFY,x:0,y:0},b={type:g.GDK_BUTTON_PRESS,x:p[0],y:p[1]};"
       "const center=g.gdk_events_get_center(a,b);const "
       "angle=g.gdk_events_get_angle(a,b);if(center.x!==p[2]||center.y!==p[3]||g.gdk_"
       "events_get_distance(a,b)!==p[4]||Math.abs(angle-p[5])>1e-10)throw new "
       "Error(JSON.stringify([p,center,angle]));}print(cases.length+pairs.length);}");
  return 0;
}
