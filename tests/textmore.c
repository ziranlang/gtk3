#include <gtk/gtk.h>
#include <stdio.h>

static const char *truth(gboolean v) {
  return v ? "true" : "false";
}

static void number(const char *expr, int expected, int pos) {
  printf("if((%s)!==%d)throw new Error('%s at %d expected %d');\n", expr, expected,
         expr, pos, expected);
}

static void boolean(const char *expr, int expected, int pos) {
  printf("if((%s)!==%s)throw new Error('%s at %d expected %s');\n", expr,
         truth(expected), expr, pos, truth(expected));
}

#define GET(method)                                                                    \
  number("m.gtk_text_iter_" #method "(i)", gtk_text_iter_##method(&i), p)
#define IS(method)                                                                     \
  boolean("m.gtk_text_iter_" #method "(i)", gtk_text_iter_##method(&i), p)
#define MOVE(method)                                                                   \
  do {                                                                                 \
    GtkTextIter j = i;                                                                 \
    puts("j=m.gtk_text_iter_copy(i);");                                                \
    boolean("m.gtk_text_iter_" #method "(j)", gtk_text_iter_##method(&j), p);          \
    number("m.gtk_text_iter_get_offset(j)", gtk_text_iter_get_offset(&j), p);          \
  } while (0)

static guint8 *encode(GtkTextBuffer *reg, GtkTextBuffer *content, const GtkTextIter *a,
                      const GtkTextIter *z, gsize *len, gpointer data) {
  (void)reg;
  (void)data;
  char *text = gtk_text_buffer_get_text(content, a, z, TRUE);
  *len = strlen(text);
  return (guint8 *)text;
}

static gboolean decode(GtkTextBuffer *reg, GtkTextBuffer *content, GtkTextIter *it,
                       const guint8 *data, gsize len, gboolean create, gpointer user,
                       GError **error) {
  (void)reg;
  (void)user;
  (void)error;
  if (!create) {
    return FALSE;
  }
  gtk_text_buffer_insert(content, it, (const char *)data, len);
  return TRUE;
}

int main(int argc, char **argv) {
  gtk_init(&argc, &argv);
  GtkTextBuffer *b = gtk_text_buffer_new(NULL);
  GtkTextIter i, a, z;
  gtk_text_buffer_set_text(b, "é😀\r\nA\n\nB\u2029Z", -1);
  puts("import * as m from 'ziran/gtk3/view';import {print} from 'ziran';export "
       "function main(){const b=m.gtk_text_buffer_new(null);let "
       "i:any=null,j:any=null;m.gtk_text_buffer_set_text(b,'é😀\\r\\nA\\n\\nB\\u2029Z',"
       "-1);");
  for (int p = 0; p <= gtk_text_buffer_get_char_count(b); p++) {
    gtk_text_buffer_get_iter_at_offset(b, &i, p);
    printf("i=m.gtk_text_buffer_get_iter_at_offset(b,%d);\n", p);
    GET(get_line);
    GET(get_line_index);
    GET(get_line_offset);
    GET(get_chars_in_line);
    GET(get_bytes_in_line);
    IS(starts_line);
    IS(ends_line);
    MOVE(forward_line);
    MOVE(backward_line);
    MOVE(forward_to_line_end);
  }
  gtk_text_buffer_set_text(b, "abcdef", -1);
  gtk_text_buffer_get_iter_at_offset(b, &a, 1);
  gtk_text_buffer_get_iter_at_offset(b, &z, 5);
  GtkTextTag *t =
      gtk_text_buffer_create_tag(b, "hide", "invisible", TRUE, "editable", FALSE, NULL);
  gtk_text_buffer_apply_tag(b, t, &a, &z);
  puts("m.gtk_text_buffer_set_text(b,'abcdef',-1);let "
       "a=m.gtk_text_buffer_get_iter_at_line_offset(b,0,1),z=m.gtk_text_buffer_get_"
       "iter_at_line_index(b,0,5);const "
       "t=m.gtk_text_buffer_create_tag(b,'hide',{invisible:true,editable:false});m.gtk_"
       "text_buffer_apply_tag(b,t,a,z);");
  number("m.gtk_text_tag_table_get_size(m.gtk_text_buffer_get_tag_table(b))",
         gtk_text_tag_table_get_size(gtk_text_buffer_get_tag_table(b)), 0);
  for (int p = 0; p <= 6; p++) {
    gtk_text_buffer_get_iter_at_offset(b, &i, p);
    printf("i=m.gtk_text_buffer_get_iter_at_offset(b,%d);\n", p);
    GET(get_visible_line_index);
    GET(get_visible_line_offset);
    boolean("m.gtk_text_iter_has_tag(i,t)", gtk_text_iter_has_tag(&i, t), p);
    boolean("m.gtk_text_iter_starts_tag(i,t)", gtk_text_iter_starts_tag(&i, t), p);
    boolean("m.gtk_text_iter_ends_tag(i,t)", gtk_text_iter_ends_tag(&i, t), p);
    boolean("m.gtk_text_iter_can_insert(i,true)", gtk_text_iter_can_insert(&i, TRUE),
            p);
  }
  gtk_text_buffer_select_range(b, &z, &a);
  puts("m.gtk_text_buffer_select_range(b,z,a);");
  boolean("m.gtk_text_buffer_get_has_selection(b)",
          gtk_text_buffer_get_has_selection(b), 0);
  GtkTextMark *left = gtk_text_buffer_create_mark(b, "L", &a, TRUE),
              *right = gtk_text_buffer_create_mark(b, NULL, &a, FALSE);
  gtk_text_buffer_insert(b, &a, "xy", -1);
  puts("const "
       "left=m.gtk_text_buffer_create_mark(b,'L',a,true),right=m.gtk_text_buffer_"
       "create_mark(b,null,a,false);m.gtk_text_buffer_insert(b,a,'xy',-1);");
  gtk_text_buffer_get_iter_at_mark(b, &i, left);
  number("m.gtk_text_iter_get_offset(m.gtk_text_buffer_get_iter_at_mark(b,left))",
         gtk_text_iter_get_offset(&i), 0);
  gtk_text_buffer_get_iter_at_mark(b, &i, right);
  number("m.gtk_text_iter_get_offset(m.gtk_text_buffer_get_iter_at_mark(b,right))",
         gtk_text_iter_get_offset(&i), 0);
  gtk_text_buffer_get_bounds(b, &a, &z);
  char *visible = gtk_text_buffer_get_text(b, &a, &z, FALSE);
  printf("if(m.gtk_text_buffer_get_text(b,m.gtk_text_buffer_get_start_iter(b),m.gtk_"
         "text_buffer_get_end_iter(b),false)!=='%s')throw new Error('visible');\n",
         visible);
  g_free(visible);
  gtk_text_buffer_delete_selection(b, FALSE, TRUE);
  puts("m.gtk_text_buffer_delete_selection(b,false,true);");
  number("m.gtk_text_buffer_get_char_count(b)", gtk_text_buffer_get_char_count(b), 0);
  boolean("m.gtk_text_buffer_get_has_selection(b)",
          gtk_text_buffer_get_has_selection(b), 0);
  gtk_text_buffer_set_text(b, "One two. Next é!", -1);
  puts("m.gtk_text_buffer_set_text(b,'One two. Next é!',-1);");
  for (int p = 0; p <= gtk_text_buffer_get_char_count(b); p++) {
    gtk_text_buffer_get_iter_at_offset(b, &i, p);
    printf("i=m.gtk_text_buffer_get_iter_at_offset(b,%d);\n", p);
    IS(is_cursor_position);
    IS(starts_word);
    IS(ends_word);
    IS(inside_word);
    IS(starts_sentence);
    IS(ends_sentence);
    IS(inside_sentence);
    MOVE(forward_cursor_position);
    MOVE(backward_cursor_position);
    MOVE(forward_word_end);
    MOVE(backward_word_start);
    MOVE(forward_sentence_end);
    MOVE(backward_sentence_start);
  }
  gtk_text_buffer_get_start_iter(b, &i);
  g_assert(gtk_text_iter_forward_search(&i, "NEXT", GTK_TEXT_SEARCH_CASE_INSENSITIVE,
                                        &a, &z, NULL));
  puts("const "
       "match=m.gtk_text_iter_forward_search(m.gtk_text_buffer_get_start_iter(b),'NEXT'"
       ",4,null);");
  number("m.gtk_text_iter_get_offset(match.start)", gtk_text_iter_get_offset(&a), 0);
  number("m.gtk_text_iter_get_offset(match.end)", gtk_text_iter_get_offset(&z), 0);
  gtk_text_buffer_set_text(b, "ab", -1);
  gtk_text_buffer_get_iter_at_offset(b, &i, 1);
  GtkTextChildAnchor *anchor = gtk_text_buffer_create_child_anchor(b, &i);
  g_object_ref(anchor);
  GdkPixbuf *pix = gdk_pixbuf_new(GDK_COLORSPACE_RGB, FALSE, 8, 1, 1);
  gtk_text_buffer_insert_pixbuf(b, &i, pix);
  puts(
      "m.gtk_text_buffer_set_text(b,'ab',-1);i=m.gtk_text_buffer_get_iter_at_offset(b,"
      "1);const "
      "anchor=m.gtk_text_buffer_create_child_anchor(b,i),pix={};m.gtk_text_buffer_"
      "insert_pixbuf(b,i,pix);a=m.gtk_text_buffer_get_start_iter(b);z=m.gtk_text_"
      "buffer_get_end_iter(b);i=m.gtk_text_buffer_get_iter_at_child_anchor(b,anchor);");
  gtk_text_buffer_get_bounds(b, &a, &z);
  gtk_text_buffer_get_iter_at_child_anchor(b, &i, anchor);
  number("m.gtk_text_iter_get_offset(i)", gtk_text_iter_get_offset(&i), 0);
  boolean("m.gtk_text_iter_get_child_anchor(i)===anchor",
          gtk_text_iter_get_child_anchor(&i) == anchor, 0);
  gtk_text_iter_forward_char(&i);
  puts("m.gtk_text_iter_forward_char(i);");
  boolean("m.gtk_text_iter_get_pixbuf(i)===pix", gtk_text_iter_get_pixbuf(&i) == pix,
          0);
  char *slice = gtk_text_iter_get_slice(&a, &z),
       *plain = gtk_text_iter_get_text(&a, &z);
  printf("if(m.gtk_text_iter_get_slice(a,z)!=='%s'||m.gtk_text_iter_get_text(a,z)!=='%"
         "s')throw new Error('embedded');\n",
         slice, plain);
  g_free(slice);
  g_free(plain);
  gtk_text_buffer_set_text(b, "abc", -1);
  puts("m.gtk_text_buffer_set_text(b,'abc',-1);");
  boolean("m.gtk_text_child_anchor_get_deleted(anchor)",
          gtk_text_child_anchor_get_deleted(anchor), 0);
  g_object_unref(anchor);
  g_object_unref(pix);
  GdkAtom mime =
      gtk_text_buffer_register_serialize_format(b, "text/x-test", encode, NULL, NULL);
  gtk_text_buffer_register_deserialize_format(b, "text/x-test", decode, NULL, NULL);
  puts("const "
       "mime=m.gtk_text_buffer_register_serialize_format(b,'text/"
       "x-test',(r:any,c:any,x:any,y:any,d:any)=>m.gtk_text_buffer_get_text(c,x,y,true)"
       ",null,null);m.gtk_"
       "text_buffer_register_deserialize_format(b,mime,(r:any,c:any,it:any,data:any,"
       "len:number,create:any,d:any)=>{if("
       "!create)return false;m.gtk_text_buffer_insert(c,it,data,len);return "
       "true;},null,null);");
  int count = 0;
  g_free(gtk_text_buffer_get_serialize_formats(b, &count));
  number("m.gtk_text_buffer_get_serialize_formats(b).length", count, 0);
  gtk_text_buffer_deserialize_set_can_create_tags(b, mime, TRUE);
  puts("m.gtk_text_buffer_deserialize_set_can_create_tags(b,mime,true);");
  boolean("m.gtk_text_buffer_deserialize_get_can_create_tags(b,mime)",
          gtk_text_buffer_deserialize_get_can_create_tags(b, mime), 0);
  gtk_text_buffer_get_bounds(b, &a, &z);
  gsize len;
  guint8 *data = gtk_text_buffer_serialize(b, b, mime, &a, &z, &len);
  puts("a=m.gtk_text_buffer_get_start_iter(b);z=m.gtk_text_buffer_get_end_iter(b);"
       "const encoded=m.gtk_text_buffer_serialize(b,b,mime,a,z);");
  boolean("m.gtk_text_buffer_deserialize(b,b,mime,z,encoded,encoded.length)",
          gtk_text_buffer_deserialize(b, b, mime, &z, data, len, NULL), 0);
  g_free(data);
  number("m.gtk_text_buffer_get_char_count(b)", gtk_text_buffer_get_char_count(b), 0);
  gtk_text_buffer_unregister_serialize_format(b, mime);
  puts("m.gtk_text_buffer_unregister_serialize_format(b,mime);");
  g_free(gtk_text_buffer_get_serialize_formats(b, &count));
  number("m.gtk_text_buffer_get_serialize_formats(b).length", count, 0);
  gtk_text_buffer_set_text(b, "a<&é", -1);
  gtk_text_buffer_get_iter_at_offset(b, &a, 1);
  gtk_text_buffer_get_iter_at_offset(b, &z, 3);
  gtk_text_buffer_apply_tag(b, t, &a, &z);
  gtk_text_buffer_get_bounds(b, &a, &z);
  mime = gtk_text_buffer_register_serialize_tagset(b, "sample");
  data = gtk_text_buffer_serialize(b, b, mime, &a, &z, &len);
  puts("m.gtk_text_buffer_set_text(b,'a<&é',-1);m.gtk_text_buffer_apply_tag(b,t,m.gtk_"
       "text_buffer_get_iter_at_offset(b,1),m.gtk_text_buffer_get_iter_at_offset(b,3));"
       "const rich=m.gtk_text_buffer_register_serialize_tagset(b,'sample');const "
       "bytes=m.gtk_text_buffer_serialize(b,b,rich,m.gtk_text_buffer_get_start_iter(b),"
       "m.gtk_text_buffer_get_end_iter(b));");
  printf("const nativeBytes=[");
  for (gsize k = 0; k < len; k++) {
    printf("%u,", data[k]);
  }
  puts("];if(bytes.length!==nativeBytes.length)throw new Error('size "
       "'+bytes.length);for(let "
       "k=0;k<bytes.length;k++){if(bytes[k]!==nativeBytes[k])throw new Error('wire "
       "'+k);}");
  GtkTextBuffer *dest = gtk_text_buffer_new(NULL);
  gtk_text_buffer_get_start_iter(dest, &i);
  gtk_text_buffer_register_deserialize_tagset(dest, "sample");
  gtk_text_buffer_deserialize_set_can_create_tags(dest, mime, TRUE);
  puts("const "
       "dest=m.gtk_text_buffer_new(null);m.gtk_text_buffer_register_deserialize_tagset("
       "dest,'sample');m.gtk_text_buffer_deserialize_set_can_create_tags(dest,rich,"
       "true);");
  boolean("m.gtk_text_buffer_deserialize(dest,dest,rich,m.gtk_text_buffer_get_start_"
          "iter(dest),nativeBytes,nativeBytes.length)",
          gtk_text_buffer_deserialize(dest, dest, mime, &i, data, len, NULL), 0);
  gtk_text_buffer_get_bounds(dest, &a, &z);
  visible = gtk_text_buffer_get_text(dest, &a, &z, FALSE);
  printf(
      "if(m.gtk_text_buffer_get_text(dest,m.gtk_text_buffer_get_start_iter(dest),m.gtk_"
      "text_buffer_get_end_iter(dest),false)!=='%s')throw new Error('decoded');\n",
      visible);
  g_free(visible);
  g_free(data);
  g_object_unref(dest);
  GtkTextBuffer *mtext = gtk_text_buffer_new(NULL);
  gtk_text_buffer_get_start_iter(mtext, &i);
  gtk_text_buffer_insert_markup(
      mtext, &i, "Hi <b>x&amp;<i>y</i></b> <span lang=\"fr\">z</span>", -1);
  puts("const "
       "mt=m.gtk_text_buffer_new(null);i=m.gtk_text_buffer_get_start_iter(mt);m.gtk_"
       "text_buffer_insert_markup(mt,i,'Hi <b>x&amp;<i>y</i></b> <span "
       "lang=\"fr\">z</span>',-1);");
  number("m.gtk_text_iter_get_offset(i)", gtk_text_iter_get_offset(&i), 0);
  number("m.gtk_text_tag_table_get_size(m.gtk_text_buffer_get_tag_table(mt))",
         gtk_text_tag_table_get_size(gtk_text_buffer_get_tag_table(mtext)), 0);
  gtk_text_buffer_get_iter_at_offset(mtext, &i, 7);
  printf("if(m.gtk_text_iter_get_language(m.gtk_text_buffer_get_iter_at_offset(mt,7))!="
         "='%s')throw new Error('language');\n",
         pango_language_to_string(gtk_text_iter_get_language(&i)));
  GtkClipboard *clip = gtk_clipboard_get(GDK_SELECTION_CLIPBOARD);
  gtk_text_buffer_get_bounds(mtext, &a, &z);
  gtk_text_buffer_select_range(mtext, &z, &a);
  gtk_text_buffer_cut_clipboard(mtext, clip, TRUE);
  puts("const "
       "clip=m.gtk_clipboard_get('CLIPBOARD');m.gtk_text_buffer_select_range(mt,m.gtk_"
       "text_buffer_get_end_iter(mt),m.gtk_text_buffer_get_start_iter(mt));m.gtk_text_"
       "buffer_cut_clipboard(mt,clip,true);");
  char *copied = gtk_clipboard_wait_for_text(clip);
  printf("if(m.gtk_clipboard_wait_for_text(clip)!=='%s')throw new Error('cut');\n",
         copied);
  g_free(copied);
  number("m.gtk_text_buffer_get_char_count(mt)", gtk_text_buffer_get_char_count(mtext),
         0);
  gtk_text_buffer_paste_clipboard(mtext, clip, NULL, TRUE);
  while (gtk_events_pending()) {
    gtk_main_iteration();
  }
  puts("m.gtk_text_buffer_paste_clipboard(mt,clip,null,true);");
  number("m.gtk_text_buffer_get_char_count(mt)", gtk_text_buffer_get_char_count(mtext),
         0);
  for (int paste = 0; paste < 2; paste++) {
    int n;
    GtkTargetEntry *entries = gtk_target_table_new_from_list(
        paste ? gtk_text_buffer_get_paste_target_list(mtext)
              : gtk_text_buffer_get_copy_target_list(mtext),
        &n);
    printf("const "
           "targets%d=m.gtk_target_table_new_from_list(m.gtk_text_buffer_get_%s_target_"
           "list(mt));if(targets%d.length!==%d)throw new Error('target count');\n",
           paste, paste ? "paste" : "copy", paste, n);
    for (int k = 0; k < n; k++) {
      printf("if(targets%d[%d].target!=='%s')throw new Error('target order');\n", paste,
             k, entries[k].target);
    }
    gtk_target_table_free(entries, n);
  }
  gtk_clipboard_clear(clip);
  g_object_unref(mtext);
  puts("print('GTK 3.24.49 text differential passed');}");
  g_object_unref(b);
  return 0;
}
