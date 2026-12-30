// GTK 3.24.49 (LGPL-2.1+) operation semantics, independently implemented.
// Reuse printing.h for media and units. ziran/pdf's book writer requires host
// services, so vector pages use PDF content streams in the ZX image filesystem.
static void api_print_operation_set_n_pages(Value op, double n) {
  if (n > 0 && n <= 2147483647 && metric(op, zx("currentPage")) < n) {
    zx_set(op, "nPages", n);
  }
}

static void api_print_operation_set_current_page(Value op, double n) {
  double count = metric(op, zx("nPages"));
  if (n >= 0 && (!count || n < count)) {
    zx_set(op, "currentPage", n);
  }
}

static void api_print_operation_set_unit(Value op, double unit) {
  zx_set(op, "unit", unit);
}

static void api_print_operation_set_job_name(Value op, Value value) {
  zx_set(op, "gtk_job_name", value);
}

static void api_print_operation_set_export_filename(Value op, Value value) {
  zx_set(op, "gtk_export_filename", value);
}

static void api_print_operation_set_custom_tab_label(Value op, Value value) {
  zx_set(op, "gtk_custom_tab_label", value);
}

static void api_print_operation_set_use_full_page(Value op, Value value) {
  zx_set(op, "gtk_use_full_page", value);
}

static void api_print_operation_set_track_print_status(Value op, Value value) {
  zx_set(op, "gtk_track_print_status", value);
}

static void api_print_operation_set_show_progress(Value op, Value value) {
  zx_set(op, "gtk_show_progress", value);
}

static void api_print_operation_set_allow_async(Value op, Value value) {
  zx_set(op, "gtk_allow_async", value);
}

static double api_print_operation_get_status(Value op) {
  return metric(op, zx("printStatus"));
}

static Value api_print_operation_get_status_string(Value op) {
  double s = api_print_operation_get_status(op);
  if (s == 1) {
    return zx("Preparing to print");
  }
  if (s == 2) {
    return zx("Generating data");
  }
  if (s == 7) {
    return zx("Finished");
  }
  if (s == 8) {
    return zx("Finished with error");
  }
  return zx("");
}

static double api_print_operation_is_finished(Value op) {
  return api_print_operation_get_status(op) >= 7;
}

static double api_print_operation_get_n_pages_to_print(Value op) {
  return zx_number(control_get(op, zx("pagesToPrint"), zx(-1)));
}

static void print_status(Value op, int status) {
  zx_set(op, "printStatus", status);
  emit_signal(op, zx("status-changed"));
}

static void api_print_operation_cancel(Value op) {
  zx_set(op, "cancelled", 1);
}

static Value api_print_operation_get_error(Value op) {
  Value error = control_get(op, zx("printError"), zx_null());
  zx_set(op, "printError", zx_null());
  return error;
}

static Value api_print_context_get_page_setup(Value c) {
  return zx_get(c, "setup");
}

static Value api_print_context_get_cairo_context(Value c) {
  return zx_get(c, "cr");
}

static double api_print_context_get_dpi_x(Value c) {
  return metric(c, zx("dpiX"));
}

static double api_print_context_get_dpi_y(Value c) {
  return metric(c, zx("dpiY"));
}

static void api_print_context_set_cairo_context(Value c, Value cr, double x, double y) {
  zx_set(c, "cr", cr);
  zx_set(c, "dpiX", x);
  zx_set(c, "dpiY", y);
}

static double print_context_extent(Value c, int height) {
  Value op = zx_get(c, "operation");
  double unit = metric(op, zx("unit"));
  double n = print_extent(zx_get(c, "setup"), height,
                          !zxv_truth(zx_get(op, "gtk_use_full_page")), unit);
  if (unit == 0) {
    n *= metric(c, height ? zx("dpiY") : zx("dpiX")) / 72;
  }
  return n;
}

static double api_print_context_get_width(Value c) {
  return print_context_extent(c, 0);
}

static double api_print_context_get_height(Value c) {
  return print_context_extent(c, 1);
}

// Physical printer limits are separate from the document's requested margins.
static double api_print_context_get_hard_margins(Value c, Value out) {
  Value margins = zx_get(c, "hardMargins");
  if (!zxv_truth(margins)) {
    return 0;
  }
  print_merge(out, margins);
  return 1;
}

static Value print_setup(Value op) {
  Value base = api_print_operation_get_default_page_setup(op),
        s = api_print_operation_get_print_settings(op);
  Value page = zxv_truth(base) ? api_page_setup_copy(base) : api_page_setup_new();
  if (api_print_settings_has_key(s, zx("orientation"))) {
    api_page_setup_set_orientation(page, api_print_settings_get_orientation(s));
  }
  Value paper = api_print_settings_get_paper_size(s);
  if (zxv_truth(paper)) {
    api_page_setup_set_paper_size(page, paper);
  }
  return page;
}

static double api_print_operation_preview_is_selected(Value op, double page) {
  Value s = api_print_operation_get_print_settings(op);
  if (!zxv_truth(s)) {
    return 1;
  }
  double mode = api_print_settings_get_print_pages(s);
  if (mode == 1) {
    return page == zx_number(control_get(op, zx("currentPage"), zx(-1)));
  }
  if (mode != 2) {
    return 1;
  }
  Value ranges = api_print_settings_get_page_ranges(s);
  for (int i = 0; i < zxv_length(ranges); i++) {
    Value r = zx_get(ranges, i);
    if (page >= zx_number(zx_get(r, "start")) && page <= zx_number(zx_get(r, "end"))) {
      return 1;
    }
  }
  return 0;
}

// Boolean signals stop at the first handler that accepts the request.
static int print_request(Value op, Value name, Value c, Value parent, int preview) {
  Value list = zx_get(op, "handlers");
  if (!zxv_truth(list)) {
    return !preview;
  }
  Value pending = zxv_range(list, 0, zxv_length(list));
  int found = 0;
  for (int after = 0; after < 2; after++) {
    for (int i = 0; i < zxv_length(pending); i++) {
      Value h = zx_get(pending, i), cb = zx_get(h, "callback"),
            data = zx_get(h, "data");
      if (!zxv_truth(cb) || zxv_truth(zx_get(h, "blocked")) ||
          metric(h, zx("after")) != after || !zx_equal(zx_get(h, "name"), name)) {
        continue;
      }
      found = 1;
      Value result =
          preview ? zx_call(cb, op, op, c, parent, data) : zx_call(cb, op, c, data);
      if (zxv_truth(result)) {
        return 1;
      }
    }
  }
  return !preview && !found;
}

static double print_complete(Value op, int result) {
  zx_set(op, "result", result);
  dispatch(op, zx("done"), 1, zx(result), zx_null(), zx_null());
  return result;
}

static double print_failure(Value op, Value message) {
  zx_set(op, "printError",
         zx_props("domain", "gtk-print-error-quark", "code", 0, "message", message));
  print_status(op, 8);
  return print_complete(op, 0);
}

static void api_print_operation_preview_end_preview(Value op) {
  if (api_print_operation_get_status(op) != 2 || !zxv_truth(zx_get(op, "preview"))) {
    return;
  }
  Value c = zx_get(op, "context");
  zx_set(op, "preview", 0);
  dispatch(op, zx("end-print"), 1, c, zx_null(), zx_null());
  print_status(op, 7);
  print_complete(op, 1);
}

static void api_print_operation_set_defer_drawing(Value op) {
  if (metric(op, zx("drawing")) == 1) {
    zx_set(op, "drawing", 2);
  }
}

static void print_draw(Value op, double page) {
  Value c = zx_get(op, "context"), setup = print_setup(op);
  dispatch(op, zx("request-page-setup"), 3, c, zx(page), setup);
  zx_set(c, "setup", setup);
  if (zxv_truth(zx_get(op, "preview"))) {
    dispatch(op, zx("got-page-size"), 2, c, setup, zx_null());
  }
  zx_set(op, "drawing", 1);
  dispatch(op, zx("draw-page"), 2, c, zx(page), zx_null());
  if (metric(op, zx("drawing")) == 1) {
    zx_set(op, "drawing", 0);
  }
}

static void api_print_operation_preview_render_page(Value op, double page) {
  if (zxv_truth(zx_get(op, "preview")) && api_print_operation_get_status(op) == 2 &&
      !metric(op, zx("drawing"))) {
    print_draw(op, page);
  }
}

// Emit an ASCII PDF object stream and track byte offsets without seeking.
static int print_pdf_write(FILE *f, Value text) {
  char *bytes = zxv_utf8(text);
  int n = 0;
  while (bytes[n]) {
    n++;
  }
  int ok = fputs(bytes, f) >= 0;
  free(bytes);
  return ok ? n : -1;
}

static int print_pdf(Value op) {
  Value pages = zx_get(op, "pdfPages"), kids = zx("");
  int count = zxv_length(pages);
  for (int i = 0; i < count; i++) {
    kids = zx_join(kids, zxv_to_string(zx(3 + 2 * i)), " 0 R ");
  }
  char *path = zxv_utf8(zx_get(op, "gtk_export_filename"));
  FILE *f = fopen(path, "w");
  free(path);
  if (!f) {
    return 0;
  }
  int pos = print_pdf_write(f, zx("%PDF-1.4\n"));
  Value offsets = zx_array();
  int objects = count * 2 + 2;
  for (int id = 1; id <= objects && pos >= 0; id++) {
    Value body = zx("");
    if (id == 1) {
      body = zx("<< /Type /Catalog /Pages 2 0 R >>");
    } else if (id == 2) {
      body = zx_join("<< /Type /Pages /Count ", zxv_to_string(zx(count)), " /Kids [",
                     kids, "] >>");
    } else {
      Value page = zx_get(pages, (id - 3) / 2);
      if (id % 2) {
        body = zx_join("<< /Type /Page /Parent 2 0 R /Resources << >> /MediaBox [0 0 ",
                       zxv_to_string(zx_get(page, "width")), " ",
                       zxv_to_string(zx_get(page, "height")), "] /Contents ",
                       zxv_to_string(zx(id + 1)), " 0 R >>");
      } else {
        Value content = zx_get(page, "content");
        char *bytes = zxv_utf8(content);
        int length = 0;
        while (bytes[length]) {
          length++;
        }
        free(bytes);
        body = zx_join("<< /Length ", zxv_to_string(zx(length)), " >>\nstream\n",
                       content, "\nendstream");
      }
    }
    zxv_append(offsets, zx(pos));
    int n = print_pdf_write(
        f, zx_join(zxv_to_string(zx(id)), " 0 obj\n", body, "\nendobj\n"));
    pos = n < 0 || n > 2147483647 - pos ? -1 : pos + n;
  }
  Value size = zxv_to_string(zx(objects + 1));
  int ok = pos >= 0 && print_pdf_write(f, zx_join("xref\n0 ", size,
                                                  "\n0000000000 65535 f \n")) >= 0;
  for (int i = 0; i < objects && ok; i++) {
    Value digits = zx_join("0000000000", zxv_to_string(zx_get(offsets, i)));
    ok = print_pdf_write(f, zx_join(zxv_units(digits, zxv_length(digits) - 10, 10),
                                    " 00000 n \n")) >= 0;
  }
  if (ok) {
    ok = print_pdf_write(f, zx_join("trailer\n<< /Size ", size,
                                    " /Root 1 0 R >>\nstartxref\n",
                                    zxv_to_string(zx(pos)), "\n%%EOF\n")) >= 0;
  }
  return fclose(f) == 0 && ok;
}

static double print_export(Value op) {
  Value c = zx_get(op, "context"), pages = zx_get(op, "pdfPages");
  while (!zxv_truth(zx_get(op, "cancelled")) &&
         zxv_length(pages) < metric(op, zx("pagesToPrint"))) {
    if (!zxv_truth(zx_get(op, "resume"))) {
      zx_set(zx_get(c, "cr"), "pdf", "");
      zx_set(op, "dispatching", 1);
      print_draw(op, zxv_length(pages));
      zx_set(op, "dispatching", 0);
      if (metric(op, zx("drawing")) == 2) {
        return 3;
      }
    }
    zx_set(op, "resume", 0);
    Value page = zx_get(c, "setup");
    zxv_append(pages, zx_props("width", api_page_setup_get_paper_width(page, 1),
                               "height", api_page_setup_get_paper_height(page, 1),
                               "content", zx_get(zx_get(c, "cr"), "pdf")));
  }
  int cancel = zxv_truth(zx_get(op, "cancelled"));
  if (cancel) {
    print_status(op, 8);
  }
  dispatch(op, zx("end-print"), 1, c, zx_null(), zx_null());
  if (cancel) {
    return print_complete(op, 2);
  }
  if (!print_pdf(op)) {
    return print_failure(op, zx("Cannot write PDF"));
  }
  return print_complete(op, 1);
}

static void api_print_operation_draw_page_finish(Value op) {
  if (metric(op, zx("drawing")) != 2) {
    return;
  }
  zx_set(op, "drawing", 0);
  if (!zxv_truth(zx_get(op, "dispatching")) && !zxv_truth(zx_get(op, "preview"))) {
    zx_set(op, "resume", 1);
    print_export(op);
  }
}

static double print_run(Value op, double action, Value parent) {
  if (api_print_operation_get_status(op) != 0) {
    return 0;
  }
  int preview = action == 2;
  if (!preview && action != 3) {
    return print_failure(op, zx("Printer service unavailable"));
  }
  if (!preview && !zxv_truth(zx_get(op, "gtk_export_filename"))) {
    return 0;
  }
  if (!zxv_truth(api_print_operation_get_print_settings(op))) {
    api_print_operation_set_print_settings(op, api_print_settings_new());
  }
  Value c = zx_props("operation", op, "setup", print_setup(op), "cr", zx_null());
  zx_set(op, "context", c);
  zx_set(op, "preview", preview);
  print_status(op, 1);
  if (preview) {
    if (!print_request(op, zx("preview"), c, parent, 1) ||
        !zxv_truth(zx_get(c, "cr"))) {
      return print_failure(op, zx("Preview requires a drawing context"));
    }
  } else {
    api_print_context_set_cairo_context(c, zx_props("pdf", ""), 72, 72);
  }
  dispatch(op, zx("begin-print"), 1, c, zx_null(), zx_null());
  while (!zxv_truth(zx_get(op, "cancelled")) &&
         !print_request(op, zx("paginate"), c, parent, 0)) {
  }
  int n = metric(op, zx("nPages")), count = n;
  if (preview) {
    count = 0;
    for (int i = 0; i < n; i++) {
      if (api_print_operation_preview_is_selected(op, i)) {
        count++;
      }
    }
  }
  zx_set(op, "pagesToPrint", count);
  if (!count) {
    api_print_operation_cancel(op);
  }
  if (!zxv_truth(zx_get(op, "cancelled"))) {
    print_status(op, 2);
  }
  if (preview && !zxv_truth(zx_get(op, "cancelled"))) {
    dispatch(op, zx("ready"), 1, c, zx_null(), zx_null());
    return zx_number(control_get(op, zx("result"), zx(3)));
  }
  zx_set(op, "pdfPages", zx_array());
  return print_export(op);
}

static double api_print_operation_run(Value op, double action, Value parent,
                                      Value error) {
  double result = print_run(op, action, parent);
  if (!result && zxv_truth(error) && zxv_truth(zx_get(op, "printError"))) {
    print_merge(error, api_print_operation_get_error(op));
  }
  return result;
}

// Pango measures text in user units per inch. Each layout owns a fresh context,
// while contexts share a font map within the image.
static Value font_catalog(Value v);

static Value api_print_context_get_pango_fontmap(Value c) {
  Value map = zx_get(zx_get(c, "cr"), "fontMap");
  if (zxv_truth(map)) {
    return map;
  }
  map = record_field(environment(), zx("printFontMap"));
  zx_set(map, "families", font_catalog(c));
  return map;
}

static Value api_print_context_create_pango_context(Value c) {
  double unit = metric(zx_get(c, "operation"), zx("unit"));
  double resolution =
      unit == 0 ? api_print_context_get_dpi_y(c) : print_units(25.4, unit);
  return zx_props("fontMap", api_print_context_get_pango_fontmap(c), "resolution",
                  resolution, "fontOptions", zx_props("hintMetrics", 1), "direction",
                  zx_get(environment(), "direction"));
}

static Value api_print_context_create_pango_layout(Value c) {
  return zx_props("context", api_print_context_create_pango_context(c), "text", "",
                  "width", -1, "height", -1, "wrap", 0, "alignment", 0, "spacing", 0);
}
