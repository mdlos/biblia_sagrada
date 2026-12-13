#ifndef BIBLE_READER_PREFS_H
#define BIBLE_READER_PREFS_H

static gint global_reader_theme = 0;
static gboolean global_continuous_scroll = FALSE;
static GtkCssProvider *global_reader_theme_provider = NULL;
static gboolean global_prefs_loaded = FALSE;

static gchar *reader_prefs_file_path (void) {
  gchar *dir = g_build_filename (g_get_user_config_dir (), "bible", NULL);
  g_mkdir_with_parents (dir, 0700);
  gchar *file = g_build_filename (dir, "reader-prefs.ini", NULL);
  g_free (dir);
  return file;
}

static void save_reader_prefs (void) {
  g_autofree gchar *path = reader_prefs_file_path ();
  g_autofree gchar *data = g_strdup_printf ("[Reader]\ntheme=%d\ncontinuous=%d\n",
                                            global_reader_theme,
                                            global_continuous_scroll ? 1 : 0);
  g_file_set_contents (path, data, -1, NULL);
}

static void load_reader_prefs_once (void) {
  if (global_prefs_loaded) return;
  global_prefs_loaded = TRUE;
  g_autofree gchar *path = reader_prefs_file_path ();
  g_autoptr(GKeyFile) kf = g_key_file_new ();
  if (g_key_file_load_from_file (kf, path, G_KEY_FILE_NONE, NULL)) {
    if (g_key_file_has_key (kf, "Reader", "theme", NULL))
      global_reader_theme = CLAMP (g_key_file_get_integer (kf, "Reader", "theme", NULL), 0, 5);
    if (g_key_file_has_key (kf, "Reader", "continuous", NULL))
      global_continuous_scroll = g_key_file_get_boolean (kf, "Reader", "continuous", NULL);
  }
}


static void on_reader_font_smaller (GtkButton *b, gpointer d) {
  on_btn_zoom_out_clicked (b, d);
}
static void on_reader_font_larger (GtkButton *b, gpointer d) {
  on_btn_zoom_in_clicked (b, d);
}
static void on_reader_font_changed (GObject *dd, GParamSpec *p, gpointer d) {
  const char *fonts[] = { "Gentium Plus", "Serif", "Sans", "Georgia", "Liberation Serif", "Monospace" };
  BibleVersesSlyde *self = BIBLE_VERSES_SLYDE (d);
  guint sel = gtk_drop_down_get_selected (GTK_DROP_DOWN (dd));
  if (sel < 6) {
    g_free (self->font_family);
    self->font_family = g_strdup (fonts[sel]);
    if (self->settings) g_settings_set_string (self->settings, "font-family", self->font_family);
    _update_display_css_font (self, self->id, self->font_family, self->font_size);
  }
}
static gboolean on_reader_cont_scroll_state (GtkSwitch *sw, gboolean state, gpointer d) {
  global_continuous_scroll = state;
  save_reader_prefs ();
  return FALSE;
}
static void on_reader_edge_reached (GtkScrolledWindow *sw, GtkPositionType pos, gpointer d) {
  BibleVersesSlyde *self = BIBLE_VERSES_SLYDE (d);
  if (global_continuous_scroll && pos == GTK_POS_BOTTOM && self->carousel != NULL) {
    bible_verses_carousel_action_next (self->carousel);
  }
}

static void apply_bible_paper_theme (gint idx) {
  const char *rules[] = {
    "",
    ".reader-themed-bg { background-image: linear-gradient(90deg, rgba(160,140,110,0.14) 0%, rgba(250,246,238,0) 4%, rgba(250,246,238,0) 96%, rgba(160,140,110,0.14) 100%), repeating-linear-gradient(0deg, rgba(180,165,140,0.04) 0px, rgba(180,165,140,0.04) 1px, transparent 1px, transparent 4px); background-color: #FAF6EE; } .reader-themed-bg textview, .reader-themed-bg textview text { background-color: transparent; color: #241E18; }",
    ".reader-themed-bg { background-image: linear-gradient(90deg, rgba(135,105,65,0.22) 0%, rgba(243,230,204,0) 5%, rgba(243,230,204,0) 95%, rgba(135,105,65,0.22) 100%), radial-gradient(circle at center, #F5E9D0 0%, #E7D3AE 100%); background-color: #EFE0C2; } .reader-themed-bg textview, .reader-themed-bg textview text { background-color: transparent; color: #362716; }",
    ".reader-themed-bg { background-image: linear-gradient(90deg, rgba(150,135,115,0.16) 0%, rgba(245,239,226,0) 4%, rgba(245,239,226,0) 96%, rgba(150,135,115,0.16) 100%); background-color: #F4EDE0; } .reader-themed-bg textview, .reader-themed-bg textview text { background-color: transparent; color: #2B2218; }",
    ".reader-themed-bg { background-image: linear-gradient(90deg, rgba(0,0,0,0.35) 0%, rgba(26,25,23,0) 4%, rgba(26,25,23,0) 96%, rgba(0,0,0,0.35) 100%); background-color: #1B1A18; } .reader-themed-bg textview, .reader-themed-bg textview text { background-color: transparent; color: #E8E1D3; }",
    ".reader-themed-bg { background-image: linear-gradient(90deg, rgba(5,10,18,0.40) 0%, rgba(16,26,40,0) 4%, rgba(16,26,40,0) 96%, rgba(5,10,18,0.40) 100%); background-color: #101A28; } .reader-themed-bg textview, .reader-themed-bg textview text { background-color: transparent; color: #DCE6F2; }"
  };
  global_reader_theme = CLAMP (idx, 0, 5);
  if (!global_reader_theme_provider) {
    global_reader_theme_provider = gtk_css_provider_new ();
    gtk_style_context_add_provider_for_display (gdk_display_get_default (), GTK_STYLE_PROVIDER (global_reader_theme_provider), GTK_STYLE_PROVIDER_PRIORITY_USER);
  }
  gtk_css_provider_load_from_string (global_reader_theme_provider, rules[global_reader_theme]);
}

static void on_paper_theme_clicked (GtkButton *b, gpointer d) {
  apply_bible_paper_theme (GPOINTER_TO_INT (g_object_get_data (G_OBJECT (b), "theme-idx")));
  save_reader_prefs ();
}

static void on_btn_reader_prefs_clicked (GtkButton *btn, gpointer d) {
  const char *fonts[] = { "Gentium Plus", "Serif", "Sans", "Georgia", "Liberation Serif", "Monospace", NULL };
  const char *names[] = { "Padrão", "Papel Bíblia", "Pergaminho", "Creme Estudo", "Noturno Couro", "Azul Noite" };
  BibleVersesSlyde *self = BIBLE_VERSES_SLYDE (d);
  GtkWidget *pop = gtk_popover_new ();
  GtkWidget *box = gtk_box_new (GTK_ORIENTATION_VERTICAL, 10);
  GtkWidget *row_sz = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 8);
  GtkWidget *btn_sm = gtk_button_new_with_label ("A-");
  GtkWidget *btn_lg = gtk_button_new_with_label ("A+");
  GtkWidget *row_fn = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 8);
  GtkWidget *dd_fn = gtk_drop_down_new_from_strings (fonts);
  GtkWidget *row_cs = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 8);
  GtkWidget *sw_cs = gtk_switch_new ();
  GtkWidget *grid_th = gtk_grid_new ();

  gtk_widget_set_parent (pop, GTK_WIDGET (btn));
  gtk_widget_add_css_class (pop, "osd");
  gtk_widget_set_margin_start (box, 12); gtk_widget_set_margin_end (box, 12);
  gtk_widget_set_margin_top (box, 12); gtk_widget_set_margin_bottom (box, 12);

  gtk_widget_set_hexpand (btn_sm, TRUE); gtk_widget_set_hexpand (btn_lg, TRUE);
  g_signal_connect (btn_sm, "clicked", G_CALLBACK (on_reader_font_smaller), self);
  g_signal_connect (btn_lg, "clicked", G_CALLBACK (on_reader_font_larger), self);
  gtk_box_append (GTK_BOX (row_sz), btn_sm); gtk_box_append (GTK_BOX (row_sz), btn_lg);
  gtk_box_append (GTK_BOX (box), row_sz);

  gtk_box_append (GTK_BOX (row_fn), gtk_label_new ("Fonte:"));
  gtk_widget_set_hexpand (dd_fn, TRUE);
  g_signal_connect (dd_fn, "notify::selected", G_CALLBACK (on_reader_font_changed), self);
  gtk_box_append (GTK_BOX (row_fn), dd_fn);
  gtk_box_append (GTK_BOX (box), row_fn);

  gtk_box_append (GTK_BOX (row_cs), gtk_label_new ("Rolagem Contínua"));
  gtk_widget_set_hexpand (sw_cs, TRUE); gtk_widget_set_halign (sw_cs, GTK_ALIGN_END);
  gtk_switch_set_active (GTK_SWITCH (sw_cs), global_continuous_scroll);
  g_signal_connect (sw_cs, "state-set", G_CALLBACK (on_reader_cont_scroll_state), self);
  gtk_box_append (GTK_BOX (row_cs), sw_cs);
  gtk_box_append (GTK_BOX (box), row_cs);

  gtk_grid_set_row_spacing (GTK_GRID (grid_th), 6);
  gtk_grid_set_column_spacing (GTK_GRID (grid_th), 6);
  for (int i = 0; i < 6; i++) {
    GtkWidget *tb = gtk_button_new_with_label (names[i]);
    g_object_set_data (G_OBJECT (tb), "theme-idx", GINT_TO_POINTER (i));
    g_signal_connect (tb, "clicked", G_CALLBACK (on_paper_theme_clicked), self);
    gtk_grid_attach (GTK_GRID (grid_th), tb, i % 3, i / 3, 1, 1);
  }
  gtk_box_append (GTK_BOX (box), grid_th);

  gtk_popover_set_child (GTK_POPOVER (pop), box);
  gtk_popover_popup (GTK_POPOVER (pop));
}
#endif
