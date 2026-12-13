#ifndef BIBLE_CARD_STUDIO_H
#define BIBLE_CARD_STUDIO_H

typedef struct {
  gchar *verse_text;
  gchar *ref_text;
  GdkPixbuf *bg_pixbuf;
  gint preset_idx;
  gdouble overlay_alpha;
  gboolean dark_text;
  gint font_size;
  GtkWidget *drawing_area;
  GtkWindow *parent_win;
  GtkWidget *drop_book;
  GtkWidget *spin_chap;
  GtkWidget *spin_verse;
  GtkWidget *spin_verse_end;
  GtkTextBuffer *edit_buf;
  GArray *book_nums;
  GPtrArray *book_names;
} CardImageStudio;

static void studio_free (gpointer data) {
  CardImageStudio *st = (CardImageStudio *) data;
  if (!st) return;
  g_free (st->verse_text);
  g_free (st->ref_text);
  if (st->bg_pixbuf) g_object_unref (st->bg_pixbuf);
  if (st->book_nums) g_array_free (st->book_nums, TRUE);
  if (st->book_names) g_ptr_array_free (st->book_names, TRUE);
  g_free (st);
}

static gchar *studio_get_db_path (void) {
  gchar *p = g_build_filename (g_get_user_data_dir (), "bible", "org.temple.Bible.db", NULL);
  if (g_file_test (p, G_FILE_TEST_EXISTS)) return p;
  g_free (p);
  return g_strdup ("/usr/share/bible/database/org.temple.Bible.db");
}

static void render_verse_card_cairo (cairo_t *cr, int width, int height, CardImageStudio *st) {
  PangoLayout *layout;
  PangoFontDescription *desc;
  cairo_font_options_t *fopts;
  g_autofree gchar *font_desc_str = NULL;
  g_autofree gchar *full_msg = NULL;
  double tx, ty;
  int text_w, scaled_pt, lw = 0, lh = 0;

  cairo_save (cr);
  cairo_set_antialias (cr, CAIRO_ANTIALIAS_BEST);

  /* 1. Fundo em alta definição (foto escolhida ou cena pré-definida estilo Canva) */
  if (st->bg_pixbuf != NULL) {
    int pw = gdk_pixbuf_get_width (st->bg_pixbuf);
    int ph = gdk_pixbuf_get_height (st->bg_pixbuf);
    double sc = MAX ((double) width / pw, (double) height / ph);
    cairo_save (cr);
    cairo_translate (cr, (width - pw * sc) / 2.0, (height - ph * sc) / 2.0);
    cairo_scale (cr, sc, sc);
    gdk_cairo_set_source_pixbuf (cr, st->bg_pixbuf, 0, 0);
    cairo_pattern_set_filter (cairo_get_source (cr), CAIRO_FILTER_BEST);
    cairo_paint (cr);
    cairo_restore (cr);
  } else {
    cairo_pattern_t *pat = cairo_pattern_create_linear (0, 0, 0, height);
    if (st->preset_idx == 1) {
      cairo_pattern_add_color_stop_rgb (pat, 0.0, 0.56, 0.65, 0.69);
      cairo_pattern_add_color_stop_rgb (pat, 0.65, 0.72, 0.78, 0.80);
      cairo_pattern_add_color_stop_rgb (pat, 1.0, 0.22, 0.24, 0.26);
    } else if (st->preset_idx == 2) {
      cairo_pattern_add_color_stop_rgb (pat, 0.0, 0.96, 0.93, 0.86);
      cairo_pattern_add_color_stop_rgb (pat, 1.0, 0.86, 0.79, 0.66);
    } else if (st->preset_idx == 3) {
      cairo_pattern_add_color_stop_rgb (pat, 0.0, 0.08, 0.12, 0.22);
      cairo_pattern_add_color_stop_rgb (pat, 1.0, 0.19, 0.24, 0.38);
    } else {
      cairo_pattern_add_color_stop_rgb (pat, 0.0, 0.16, 0.36, 0.58);
      cairo_pattern_add_color_stop_rgb (pat, 1.0, 0.42, 0.66, 0.82);
    }
    cairo_set_source (cr, pat);
    cairo_paint (cr);
    cairo_pattern_destroy (pat);
  }

  /* 2. Camada suave de leitura sem bordas artificiais */
  if (st->overlay_alpha > 0.0) {
    if (st->dark_text) cairo_set_source_rgba (cr, 1.0, 1.0, 1.0, st->overlay_alpha);
    else cairo_set_source_rgba (cr, 0.0, 0.0, 0.0, st->overlay_alpha);
    cairo_paint (cr);
  }

  /* 3. Tipografia limpa estilo Canva */
  layout = pango_cairo_create_layout (cr);
  fopts = cairo_font_options_create ();
  cairo_font_options_set_antialias (fopts, CAIRO_ANTIALIAS_SUBPIXEL);
  cairo_font_options_set_hint_style (fopts, CAIRO_HINT_STYLE_SLIGHT);
  pango_cairo_context_set_font_options (pango_layout_get_context (layout), fopts);
  cairo_font_options_destroy (fopts);

  text_w = (int) (width * 0.84);
  pango_layout_set_width (layout, text_w * PANGO_SCALE);
  pango_layout_set_wrap (layout, PANGO_WRAP_WORD_CHAR);
  pango_layout_set_alignment (layout, PANGO_ALIGN_CENTER);
  pango_layout_set_spacing (layout, 4 * PANGO_SCALE);

  scaled_pt = (int) ((double) st->font_size * ((double) width / 400.0));
  font_desc_str = g_strdup_printf ("Sans %d", MAX (11, scaled_pt));
  desc = pango_font_description_from_string (font_desc_str);
  pango_layout_set_font_description (layout, desc);
  pango_font_description_free (desc);

  if (st->ref_text && *st->ref_text)
    full_msg = g_strdup_printf ("%s\n%s", st->verse_text ? st->verse_text : "", st->ref_text);
  else
    full_msg = g_strdup (st->verse_text ? st->verse_text : "");

  pango_layout_set_text (layout, full_msg, -1);
  pango_layout_get_pixel_size (layout, &lw, &lh);
  tx = (width - lw) / 2.0;
  ty = (height - lh) / 2.0;

  /* Sombra sutil para nitidez */
  cairo_move_to (cr, tx + 1.5, ty + 1.5);
  if (st->dark_text) cairo_set_source_rgba (cr, 1.0, 1.0, 1.0, 0.35);
  else cairo_set_source_rgba (cr, 0.0, 0.0, 0.0, 0.45);
  pango_cairo_show_layout (cr, layout);

  cairo_move_to (cr, tx, ty);
  if (st->dark_text) cairo_set_source_rgb (cr, 0.07, 0.07, 0.07);
  else cairo_set_source_rgb (cr, 1.0, 1.0, 1.0);
  pango_cairo_show_layout (cr, layout);

  g_object_unref (layout);
  cairo_restore (cr);
}

static void on_studio_draw (GtkDrawingArea *a, cairo_t *cr, int w, int h, gpointer d) {
  render_verse_card_cairo (cr, w, h, (CardImageStudio *) d);
}
static void on_edit_buf_changed (GtkTextBuffer *buf, gpointer d) {
  CardImageStudio *st = (CardImageStudio *) d;
  GtkTextIter s, e;
  gtk_text_buffer_get_bounds (buf, &s, &e);
  g_free (st->verse_text);
  st->verse_text = gtk_text_buffer_get_text (buf, &s, &e, FALSE);
  gtk_widget_queue_draw (st->drawing_area);
}
static void on_load_verse_clicked (GtkButton *b, gpointer d) {
  CardImageStudio *st = (CardImageStudio *) d;
  guint idx = gtk_drop_down_get_selected (GTK_DROP_DOWN (st->drop_book));
  gint chap = gtk_spin_button_get_value_as_int (GTK_SPIN_BUTTON (st->spin_chap));
  gint v1 = gtk_spin_button_get_value_as_int (GTK_SPIN_BUTTON (st->spin_verse));
  gint v2 = gtk_spin_button_get_value_as_int (GTK_SPIN_BUTTON (st->spin_verse_end));
  GSettings *vs; gint vid, bnum; const gchar *bname;
  g_autofree gchar *db = NULL, *sql = NULL, *out = NULL, *vsql = NULL, *vout = NULL;
  if (!st->book_nums || idx >= st->book_nums->len) return;
  if (v2 < v1) v2 = v1;
  bnum = g_array_index (st->book_nums, gint, idx);
  bname = (const gchar *) g_ptr_array_index (st->book_names, idx);
  vs = g_settings_new ("org.temple.Bible");
  vid = g_settings_get_int (vs, "locale-version");
  g_object_unref (vs);
  db = studio_get_db_path ();
  vsql = g_strdup_printf ("sqlite3 \"%s\" \"SELECT version FROM bibleVersion WHERE id=%d LIMIT 1;\"", db, vid);
  g_spawn_command_line_sync (vsql, &vout, NULL, NULL, NULL);
  sql = g_strdup_printf ("sqlite3 \"%s\" \"SELECT group_concat('[' || vNumber || '] ' || vText, ' ') FROM (SELECT vNumber, vText FROM bible WHERE bNumber=%d AND cNumber=%d AND vNumber BETWEEN %d AND %d AND version_id=%d ORDER BY vNumber);\"", db, bnum, chap, v1, v2, vid);
  if (g_spawn_command_line_sync (sql, &out, NULL, NULL, NULL) && out != NULL && *g_strstrip (out) != '\0') {
    const gchar *ver_tag = (vout && *g_strstrip (vout)) ? g_strstrip (vout) : "";
    g_free (st->ref_text);
    if (v2 > v1)
      st->ref_text = g_strdup_printf ("%s %d:%d-%d %s", bname, chap, v1, v2, ver_tag);
    else
      st->ref_text = g_strdup_printf ("%s %d:%d %s", bname, chap, v1, ver_tag);
    g_strstrip (st->ref_text);
    gtk_text_buffer_set_text (st->edit_buf, g_strstrip (out), -1);
  }
}
static void on_bg_file_chosen (GObject *src, GAsyncResult *res, gpointer d) {
  CardImageStudio *st = (CardImageStudio *) d;
  g_autoptr(GFile) file = gtk_file_dialog_open_finish (GTK_FILE_DIALOG (src), res, NULL);
  if (file) {
    g_autofree gchar *path = g_file_get_path (file);
    GdkPixbuf *pb = path ? gdk_pixbuf_new_from_file (path, NULL) : NULL;
    if (pb) { if (st->bg_pixbuf) g_object_unref (st->bg_pixbuf); st->bg_pixbuf = pb; gtk_widget_queue_draw (st->drawing_area); }
  }
}
static void on_btn_choose_bg_clicked (GtkButton *b, gpointer d) {
  CardImageStudio *st = (CardImageStudio *) d;
  GtkFileDialog *dlg = gtk_file_dialog_new ();
  GtkFileFilter *flt = gtk_file_filter_new ();
  GListStore *flts = g_list_store_new (GTK_TYPE_FILE_FILTER);
  gtk_file_dialog_set_title (dlg, "Escolher Imagem de Fundo");
  gtk_file_filter_set_name (flt, "Imagens (PNG, JPG, WebP)");
  gtk_file_filter_add_pixbuf_formats (flt);
  g_list_store_append (flts, flt);
  gtk_file_dialog_set_filters (dlg, G_LIST_MODEL (flts));
  g_object_unref (flt); g_object_unref (flts);
  gtk_file_dialog_open (dlg, st->parent_win, NULL, on_bg_file_chosen, st);
  g_object_unref (dlg);
}
static void on_preset_changed (GObject *dd, GParamSpec *p, gpointer d) {
  CardImageStudio *st = (CardImageStudio *) d;
  guint sel = gtk_drop_down_get_selected (GTK_DROP_DOWN (dd));
  if (st->bg_pixbuf) { g_object_unref (st->bg_pixbuf); st->bg_pixbuf = NULL; }
  st->preset_idx = (gint) sel; st->dark_text = (sel == 1 || sel == 2);
  gtk_widget_queue_draw (st->drawing_area);
}
static void on_overlay_changed (GtkRange *r, gpointer d) { ((CardImageStudio *) d)->overlay_alpha = gtk_range_get_value (r); gtk_widget_queue_draw (((CardImageStudio *) d)->drawing_area); }
static void on_font_size_changed (GtkSpinButton *s, gpointer d) { ((CardImageStudio *) d)->font_size = gtk_spin_button_get_value_as_int (s); gtk_widget_queue_draw (((CardImageStudio *) d)->drawing_area); }
static void on_text_color_toggled (GtkToggleButton *b, gpointer d) { ((CardImageStudio *) d)->dark_text = gtk_toggle_button_get_active (b); gtk_widget_queue_draw (((CardImageStudio *) d)->drawing_area); }
static void on_export_save_chosen (GObject *source, GAsyncResult *res, gpointer d) {
  CardImageStudio *st = (CardImageStudio *) d;
  g_autoptr(GFile) file = gtk_file_dialog_save_finish (GTK_FILE_DIALOG (source), res, NULL);
  if (file) {
    g_autofree gchar *path = g_file_get_path (file);
    if (path) {
      cairo_surface_t *surf = cairo_image_surface_create (CAIRO_FORMAT_ARGB32, 1440, 1440);
      cairo_t *cr = cairo_create (surf);
      render_verse_card_cairo (cr, 1440, 1440, st);
      cairo_surface_write_to_png (surf, path);
      cairo_destroy (cr);
      cairo_surface_destroy (surf);
    }
  }
}
static void on_btn_export_png_clicked (GtkButton *b, gpointer d) {
  CardImageStudio *st = (CardImageStudio *) d;
  GtkFileDialog *dlg = gtk_file_dialog_new ();
  gtk_file_dialog_set_title (dlg, "Exportar Imagem em Alta Resolução (PNG)");
  gtk_file_dialog_set_initial_name (dlg, "versiculo-biblia.png");
  gtk_file_dialog_save (dlg, st->parent_win, NULL, on_export_save_chosen, st);
  g_object_unref (dlg);
}
static void studio_populate_books (CardImageStudio *st, GtkStringList *slist) {
  GSettings *vs = g_settings_new ("org.temple.Bible");
  gint vid = g_settings_get_int (vs, "locale-version");
  g_autofree gchar *db = studio_get_db_path ();
  g_autofree gchar *sql = g_strdup_printf ("sqlite3 \"%s\" \"SELECT bNumber || '|' || bName FROM bibleRef WHERE locale LIKE 'pt%%' AND bNumber IN (SELECT DISTINCT bNumber FROM bible WHERE version_id=%d) ORDER BY bNumber;\"", db, vid);
  g_autofree gchar *out = NULL;
  g_object_unref (vs);
  st->book_nums = g_array_new (FALSE, FALSE, sizeof (gint));
  st->book_names = g_ptr_array_new_with_free_func (g_free);
  if (g_spawn_command_line_sync (sql, &out, NULL, NULL, NULL) && out != NULL) {
    gchar **lines = g_strsplit (out, "\n", -1);
    for (int i = 0; lines[i] != NULL; i++) {
      if (strchr (lines[i], '|') != NULL) {
        gchar **p = g_strsplit (lines[i], "|", 2);
        gint bn = atoi (p[0]);
        g_array_append_val (st->book_nums, bn);
        g_ptr_array_add (st->book_names, g_strdup (p[1]));
        gtk_string_list_append (slist, p[1]);
        g_strfreev (p);
      }
    }
    g_strfreev (lines);
  }
}
static void open_card_image_studio (const gchar *verse, const gchar *ref, GtkWidget *widget) {
  const char *presets[] = { "Céu Azul", "Montanha Clara", "Pergaminho", "Noite Estrelada", NULL };
  CardImageStudio *st = g_new0 (CardImageStudio, 1);
  GtkWidget *win, *toolbar, *header, *btn_export, *scroll, *vbox, *frame, *da, *row_bible, *btn_load, *tv_frame, *tv_sc, *tv, *row1, *btn_bg, *drop, *row2, *scale, *spin, *tgl;
  GtkStringList *slist; GtkRoot *root;
  st->verse_text = g_strdup (verse); st->ref_text = g_strdup (ref); st->overlay_alpha = 0.15; st->font_size = 18;
  win = adw_window_new (); st->parent_win = GTK_WINDOW (win);
  gtk_window_set_title (GTK_WINDOW (win), "Criar e Exportar Imagem");
  gtk_window_set_default_size (GTK_WINDOW (win), 540, 760); gtk_window_set_modal (GTK_WINDOW (win), TRUE);
  root = gtk_widget_get_root (widget);
  if (GTK_IS_WINDOW (root)) gtk_window_set_transient_for (GTK_WINDOW (win), GTK_WINDOW (root));
  g_object_set_data_full (G_OBJECT (win), "studio-data", st, studio_free);
  toolbar = adw_toolbar_view_new (); header = adw_header_bar_new ();
  adw_toolbar_view_add_top_bar (ADW_TOOLBAR_VIEW (toolbar), header);
  btn_export = gtk_button_new_with_label ("Exportar PNG"); gtk_widget_add_css_class (btn_export, "suggested-action");
  g_signal_connect (btn_export, "clicked", G_CALLBACK (on_btn_export_png_clicked), st);
  adw_header_bar_pack_end (ADW_HEADER_BAR (header), btn_export);
  scroll = gtk_scrolled_window_new (); vbox = gtk_box_new (GTK_ORIENTATION_VERTICAL, 10);
  gtk_widget_set_margin_start (vbox, 16); gtk_widget_set_margin_end (vbox, 16); gtk_widget_set_margin_top (vbox, 10); gtk_widget_set_margin_bottom (vbox, 16);
  frame = gtk_frame_new (NULL); da = gtk_drawing_area_new (); st->drawing_area = da;
  gtk_drawing_area_set_content_width (GTK_DRAWING_AREA (da), 340); gtk_drawing_area_set_content_height (GTK_DRAWING_AREA (da), 340);
  gtk_drawing_area_set_draw_func (GTK_DRAWING_AREA (da), on_studio_draw, st, NULL);
  gtk_frame_set_child (GTK_FRAME (frame), da); gtk_widget_set_halign (frame, GTK_ALIGN_CENTER); gtk_box_append (GTK_BOX (vbox), frame);
  row_bible = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 6); slist = gtk_string_list_new (NULL); studio_populate_books (st, slist);
  st->drop_book = gtk_drop_down_new (G_LIST_MODEL (slist), NULL); gtk_widget_set_hexpand (st->drop_book, TRUE); gtk_box_append (GTK_BOX (row_bible), st->drop_book);
  st->spin_chap = gtk_spin_button_new_with_range (1, 150, 1); gtk_widget_set_tooltip_text (st->spin_chap, "Capítulo"); gtk_box_append (GTK_BOX (row_bible), st->spin_chap);
  st->spin_verse = gtk_spin_button_new_with_range (1, 176, 1); gtk_widget_set_tooltip_text (st->spin_verse, "Versículo inicial"); gtk_box_append (GTK_BOX (row_bible), st->spin_verse);
  st->spin_verse_end = gtk_spin_button_new_with_range (1, 176, 1); gtk_widget_set_tooltip_text (st->spin_verse_end, "Versículo final"); gtk_box_append (GTK_BOX (row_bible), st->spin_verse_end);
  btn_load = gtk_button_new_with_label ("Carregar"); g_signal_connect (btn_load, "clicked", G_CALLBACK (on_load_verse_clicked), st); gtk_box_append (GTK_BOX (row_bible), btn_load);
  gtk_box_append (GTK_BOX (vbox), row_bible);
  tv_frame = gtk_frame_new (NULL); tv_sc = gtk_scrolled_window_new (); gtk_widget_set_size_request (tv_sc, -1, 76);
  tv = gtk_text_view_new (); gtk_text_view_set_wrap_mode (GTK_TEXT_VIEW (tv), GTK_WRAP_WORD_CHAR);
  gtk_text_view_set_left_margin (GTK_TEXT_VIEW (tv), 10); gtk_text_view_set_right_margin (GTK_TEXT_VIEW (tv), 10);
  gtk_text_view_set_top_margin (GTK_TEXT_VIEW (tv), 8); gtk_text_view_set_bottom_margin (GTK_TEXT_VIEW (tv), 8);
  st->edit_buf = gtk_text_view_get_buffer (GTK_TEXT_VIEW (tv)); gtk_text_buffer_set_text (st->edit_buf, verse ? verse : "", -1);
  g_signal_connect (st->edit_buf, "changed", G_CALLBACK (on_edit_buf_changed), st);
  gtk_scrolled_window_set_child (GTK_SCROLLED_WINDOW (tv_sc), tv); gtk_frame_set_child (GTK_FRAME (tv_frame), tv_sc); gtk_box_append (GTK_BOX (vbox), tv_frame);
  row1 = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 8); btn_bg = gtk_button_new_with_label ("Escolher Imagem de Fundo..."); gtk_widget_set_hexpand (btn_bg, TRUE);
  g_signal_connect (btn_bg, "clicked", G_CALLBACK (on_btn_choose_bg_clicked), st); gtk_box_append (GTK_BOX (row1), btn_bg);
  drop = gtk_drop_down_new_from_strings (presets); g_signal_connect (drop, "notify::selected", G_CALLBACK (on_preset_changed), st); gtk_box_append (GTK_BOX (row1), drop);
  gtk_box_append (GTK_BOX (vbox), row1);
  row2 = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 8); gtk_box_append (GTK_BOX (row2), gtk_label_new ("Contraste:"));
  scale = gtk_scale_new_with_range (GTK_ORIENTATION_HORIZONTAL, 0.0, 0.75, 0.05); gtk_range_set_value (GTK_RANGE (scale), 0.15); gtk_widget_set_hexpand (scale, TRUE);
  g_signal_connect (scale, "value-changed", G_CALLBACK (on_overlay_changed), st); gtk_box_append (GTK_BOX (row2), scale);
  spin = gtk_spin_button_new_with_range (12, 34, 1); gtk_spin_button_set_value (GTK_SPIN_BUTTON (spin), 18);
  g_signal_connect (spin, "value-changed", G_CALLBACK (on_font_size_changed), st); gtk_box_append (GTK_BOX (row2), spin);
  tgl = gtk_toggle_button_new_with_label ("Texto Escuro"); g_signal_connect (tgl, "toggled", G_CALLBACK (on_text_color_toggled), st); gtk_box_append (GTK_BOX (row2), tgl);
  gtk_box_append (GTK_BOX (vbox), row2);
  gtk_scrolled_window_set_child (GTK_SCROLLED_WINDOW (scroll), vbox); adw_toolbar_view_set_content (ADW_TOOLBAR_VIEW (toolbar), scroll);
  adw_window_set_content (ADW_WINDOW (win), toolbar); gtk_window_present (GTK_WINDOW (win));
}
#endif
