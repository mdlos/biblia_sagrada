#ifndef BIBLE_INTERLINEAR_H
#define BIBLE_INTERLINEAR_H

static GtkCssProvider *interlinear_css_provider = NULL;

static void ensure_interlinear_css (void) {
  const char *css =
    ".interlinear-page { background-color: #FAF9F6; color: #1E1C1A; }"
    ".interlinear-verse-card { background-color: #FFFFFF; border: 1px solid rgba(0,0,0,0.08); border-radius: 12px; padding: 14px; margin: 8px 14px; box-shadow: 0 2px 6px rgba(0,0,0,0.04); }"
    ".interlinear-vnum { background-color: #EFECE6; color: #5C4B3B; border-radius: 99px; padding: 2px 9px; font-weight: bold; font-size: 10pt; }"
    ".interlinear-word-btn { background-color: #FDFCFA; border: 1px solid rgba(120,30,45,0.18); border-radius: 10px; padding: 8px 12px; margin: 3px; }"
    ".interlinear-word-btn:hover { background-color: #F9F2F3; border-color: #7A1C2A; }"
    ".interlinear-heb { font-size: 20pt; font-weight: bold; color: #1A1614; }"
    ".interlinear-translit { font-size: 9.5pt; font-style: italic; color: #6E655F; }"
    ".interlinear-pt { font-size: 10.5pt; font-weight: 600; color: #2D2926; }"
    ".interlinear-full-pt { font-size: 11.5pt; color: #3D3732; border-top: 1px dashed rgba(0,0,0,0.12); padding-top: 8px; margin-top: 8px; }"
    ".interlinear-lex-title { font-size: 22pt; font-weight: bold; color: #7A1C2A; }"
    ".interlinear-lex-badge { font-size: 9pt; font-weight: bold; color: #7A1C2A; letter-spacing: 1px; }";

  if (!interlinear_css_provider) {
    interlinear_css_provider = gtk_css_provider_new ();
    gtk_style_context_add_provider_for_display (
      gdk_display_get_default (),
      GTK_STYLE_PROVIDER (interlinear_css_provider),
      GTK_STYLE_PROVIDER_PRIORITY_USER
    );
    gtk_css_provider_load_from_string (interlinear_css_provider, css);
  }
}

static gchar *transliterate_hebrew_word (const gchar *word) {
  GString *out = g_string_new ("");
  const gchar *p;
  if (!word) return g_string_free (out, FALSE);
  for (p = word; *p != '\0'; p = g_utf8_next_char (p)) {
    gunichar c = g_utf8_get_char (p);
    switch (c) {
      case 0x05D0: g_string_append (out, "'"); break;
      case 0x05D1: g_string_append (out, "b"); break;
      case 0x05D2: g_string_append (out, "g"); break;
      case 0x05D3: g_string_append (out, "d"); break;
      case 0x05D4: g_string_append (out, "h"); break;
      case 0x05D5: g_string_append (out, "v"); break;
      case 0x05D6: g_string_append (out, "z"); break;
      case 0x05D7: g_string_append (out, "ch"); break;
      case 0x05D8: g_string_append (out, "t"); break;
      case 0x05D9: g_string_append (out, "y"); break;
      case 0x05DA: case 0x05DB: g_string_append (out, "k"); break;
      case 0x05DC: g_string_append (out, "l"); break;
      case 0x05DD: case 0x05DE: g_string_append (out, "m"); break;
      case 0x05DF: case 0x05E0: g_string_append (out, "n"); break;
      case 0x05E1: g_string_append (out, "s"); break;
      case 0x05E2: g_string_append (out, "'"); break;
      case 0x05E3: case 0x05E4: g_string_append (out, "p"); break;
      case 0x05E5: case 0x05E6: g_string_append (out, "ts"); break;
      case 0x05E7: g_string_append (out, "q"); break;
      case 0x05E8: g_string_append (out, "r"); break;
      case 0x05E9: g_string_append (out, "sh"); break;
      case 0x05EA: g_string_append (out, "t"); break;
      case 0x05B0: g_string_append (out, "e"); break;
      case 0x05B1: case 0x05B5: case 0x05B6: g_string_append (out, "e"); break;
      case 0x05B2: case 0x05B7: case 0x05B8: g_string_append (out, "a"); break;
      case 0x05B3: case 0x05B9: case 0x05BA: g_string_append (out, "o"); break;
      case 0x05B4: g_string_append (out, "i"); break;
      case 0x05BB: g_string_append (out, "u"); break;
      default: break;
    }
  }
  if (out->len == 0) g_string_append (out, word);
  return g_string_free (out, FALSE);
}

static gchar *lookup_dictionary_meaning (const gchar *pt_word, const gchar *heb_word) {
  GdaDataModel *m = NULL;
  GError *err = NULL;
  g_autofree gchar *clean = g_strdup (pt_word ? pt_word : "");
  GString *res = g_string_new ("");
  g_strdelimit (clean, ",.;:!?\"'()[]{}", ' ');
  g_strstrip (clean);

  if (strlen (clean) >= 3) {
    GString *esc = g_string_new ("");
    for (const gchar *p = clean; *p; p++) {
      if (*p == '\'') g_string_append (esc, "''");
      else g_string_append_c (esc, *p);
    }
    g_autofree gchar *sql = g_strdup_printf (
      "SELECT term, definition FROM bibleDictionary WHERE term LIKE '%%%s%%' LIMIT 2;", esc->str);
    m = gda_connection_execute_select_command (g_orm_context_get_conn (tools_context_get_default ()), sql, &err);
    if (m && gda_data_model_get_n_rows (m) > 0) {
      for (int r = 0; r < gda_data_model_get_n_rows (m); r++) {
        const GValue *vt = gda_data_model_get_value_at (m, 0, r, &err);
        const GValue *vd = gda_data_model_get_value_at (m, 1, r, &err);
        if (vt && vd && G_VALUE_HOLDS_STRING (vt) && G_VALUE_HOLDS_STRING (vd)) {
          if (res->len > 0) g_string_append (res, "\n\n");
          g_string_append_printf (res, "• %s: %s", g_value_get_string (vt), g_value_get_string (vd));
        }
      }
    }
    if (m) g_object_unref (m);
    if (err) g_error_free (err);
    g_string_free (esc, TRUE);
  }
  if (res->len == 0) {
    g_string_append_printf (res,
      "Termo original (%s) correlacionado ao português \"%s\" neste versículo.\n"
      "Dica de estudo: observe a raiz consonantal hebraica e o contexto sintático na tradução Almeida.",
      heb_word ? heb_word : "", clean);
  }
  return g_string_free (res, FALSE);
}

typedef struct {
  gchar *heb;
  gchar *translit;
  gchar *pt;
  gchar *full_pt;
  GtkWidget *parent_ref;
} InterlinearWordData;

static void interlinear_word_free (gpointer d) {
  InterlinearWordData *w = (InterlinearWordData *) d;
  if (!w) return;
  g_free (w->heb);
  g_free (w->translit);
  g_free (w->pt);
  g_free (w->full_pt);
  g_free (w);
}

static void on_interlinear_word_clicked (GtkButton *btn, gpointer d) {
  InterlinearWordData *w = (InterlinearWordData *) d;
  g_autofree gchar *meaning = lookup_dictionary_meaning (w->pt, w->heb);
  GtkWidget *dlg = adw_window_new ();
  GtkWidget *vbox = gtk_box_new (GTK_ORIENTATION_VERTICAL, 10);
  GtkWidget *hdr = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 10);
  GtkWidget *lbl_heb = gtk_label_new (w->heb);
  GtkWidget *tr_box = gtk_box_new (GTK_ORIENTATION_VERTICAL, 2);
  GtkWidget *lbl_tr = gtk_label_new (w->translit);
  GtkWidget *lbl_pt = gtk_label_new (w->pt);
  GtkWidget *lbl_badge = gtk_label_new ("SENTIDO NESTE VERSÍCULO");
  GtkWidget *sc = gtk_scrolled_window_new ();
  GtkWidget *lbl_desc = gtk_label_new (meaning);
  GtkWidget *btn_close = gtk_button_new_with_label ("Fechar");
  GtkRoot *root = gtk_widget_get_root (GTK_WIDGET (btn));

  gtk_window_set_title (GTK_WINDOW (dlg), "Estudo Léxico Hebraico");
  gtk_window_set_default_size (GTK_WINDOW (dlg), 420, 340);
  gtk_window_set_modal (GTK_WINDOW (dlg), TRUE);
  if (GTK_IS_WINDOW (root)) gtk_window_set_transient_for (GTK_WINDOW (dlg), GTK_WINDOW (root));

  gtk_widget_set_margin_start (vbox, 18); gtk_widget_set_margin_end (vbox, 18);
  gtk_widget_set_margin_top (vbox, 16); gtk_widget_set_margin_bottom (vbox, 16);

  gtk_widget_add_css_class (lbl_heb, "interlinear-lex-title");
  gtk_box_append (GTK_BOX (hdr), lbl_heb);

  gtk_label_set_xalign (GTK_LABEL (lbl_tr), 0.0);
  gtk_widget_add_css_class (lbl_tr, "interlinear-translit");
  gtk_label_set_xalign (GTK_LABEL (lbl_pt), 0.0);
  gtk_widget_add_css_class (lbl_pt, "interlinear-pt");
  gtk_box_append (GTK_BOX (tr_box), lbl_tr);
  gtk_box_append (GTK_BOX (tr_box), lbl_pt);
  gtk_box_append (GTK_BOX (hdr), tr_box);
  gtk_box_append (GTK_BOX (vbox), hdr);

  gtk_label_set_xalign (GTK_LABEL (lbl_badge), 0.0);
  gtk_widget_add_css_class (lbl_badge, "interlinear-lex-badge");
  gtk_box_append (GTK_BOX (vbox), lbl_badge);

  gtk_widget_set_vexpand (sc, TRUE);
  gtk_label_set_wrap (GTK_LABEL (lbl_desc), TRUE);
  gtk_label_set_xalign (GTK_LABEL (lbl_desc), 0.0);
  gtk_label_set_yalign (GTK_LABEL (lbl_desc), 0.0);
  gtk_scrolled_window_set_child (GTK_SCROLLED_WINDOW (sc), lbl_desc);
  gtk_box_append (GTK_BOX (vbox), sc);

  gtk_widget_add_css_class (btn_close, "suggested-action");
  g_signal_connect_swapped (btn_close, "clicked", G_CALLBACK (gtk_window_close), dlg);
  gtk_box_append (GTK_BOX (vbox), btn_close);

  adw_window_set_content (ADW_WINDOW (dlg), vbox);
  gtk_window_present (GTK_WINDOW (dlg));
}

static GtkWidget *build_interlinear_verse_card (guint vnum, const gchar *heb_text, const gchar *pt_text) {
  GtkWidget *card = gtk_box_new (GTK_ORIENTATION_VERTICAL, 8);
  GtkWidget *top = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 8);
  g_autofree gchar *vstr = g_strdup_printf ("%u", vnum);
  GtkWidget *badge = gtk_label_new (vstr);
  GtkWidget *fb = gtk_flow_box_new ();
  GtkWidget *full_lbl = gtk_label_new (pt_text ? pt_text : "");
  gchar **hwords = g_strsplit (heb_text ? heb_text : "", " ", -1);
  gchar **pwords = g_strsplit (pt_text ? pt_text : "", " ", -1);
  guint hlen = g_strv_length (hwords);
  guint plen = g_strv_length (pwords);

  gtk_widget_add_css_class (card, "interlinear-verse-card");
  gtk_widget_add_css_class (badge, "interlinear-vnum");
  gtk_box_append (GTK_BOX (top), badge);
  gtk_box_append (GTK_BOX (card), top);

  gtk_flow_box_set_selection_mode (GTK_FLOW_BOX (fb), GTK_SELECTION_NONE);
  gtk_flow_box_set_max_children_per_line (GTK_FLOW_BOX (fb), 10);
  gtk_flow_box_set_min_children_per_line (GTK_FLOW_BOX (fb), 2);
  gtk_widget_set_direction (fb, GTK_TEXT_DIR_RTL);

  for (guint i = 0; i < hlen; i++) {
    if (!hwords[i] || *g_strstrip (hwords[i]) == '\0') continue;
    guint pt_idx = (hlen > 0 && plen > 0) ? (guint) (((double) i / (double) hlen) * (double) plen) : 0;
    if (pt_idx >= plen && plen > 0) pt_idx = plen - 1;
    const gchar *pt_match = (plen > 0) ? pwords[pt_idx] : "";
    gchar *tr = transliterate_hebrew_word (hwords[i]);

    InterlinearWordData *wd = g_new0 (InterlinearWordData, 1);
    wd->heb = g_strdup (hwords[i]);
    wd->translit = tr;
    wd->pt = g_strdup (pt_match);
    wd->full_pt = g_strdup (pt_text);

    GtkWidget *wbtn = gtk_button_new ();
    GtkWidget *wbox = gtk_box_new (GTK_ORIENTATION_VERTICAL, 2);
    GtkWidget *lh = gtk_label_new (wd->heb);
    GtkWidget *lt = gtk_label_new (wd->translit);
    GtkWidget *lp = gtk_label_new (wd->pt);

    gtk_widget_set_direction (wbtn, GTK_TEXT_DIR_LTR);
    gtk_widget_add_css_class (wbtn, "interlinear-word-btn");
    gtk_widget_add_css_class (lh, "interlinear-heb");
    gtk_widget_add_css_class (lt, "interlinear-translit");
    gtk_widget_add_css_class (lp, "interlinear-pt");

    gtk_box_append (GTK_BOX (wbox), lh);
    gtk_box_append (GTK_BOX (wbox), lt);
    gtk_box_append (GTK_BOX (wbox), lp);
    gtk_button_set_child (GTK_BUTTON (wbtn), wbox);
    g_object_set_data_full (G_OBJECT (wbtn), "word-data", wd, interlinear_word_free);
    g_signal_connect (wbtn, "clicked", G_CALLBACK (on_interlinear_word_clicked), wd);
    gtk_flow_box_append (GTK_FLOW_BOX (fb), wbtn);
  }
  gtk_box_append (GTK_BOX (card), fb);

  gtk_label_set_wrap (GTK_LABEL (full_lbl), TRUE);
  gtk_label_set_xalign (GTK_LABEL (full_lbl), 0.0);
  gtk_widget_add_css_class (full_lbl, "interlinear-full-pt");
  gtk_box_append (GTK_BOX (card), full_lbl);

  g_strfreev (hwords);
  g_strfreev (pwords);
  return card;
}

typedef struct {
  GtkWidget *drop_book;
  GtkWidget *spin_chap;
  GtkWidget *drop_v1;
  GtkWidget *drop_v2;
  GtkWidget *list_box;
  GArray *book_nums;
  GArray *ver_ids;
} InterlinearStudio;

static void interlinear_studio_free (gpointer d) {
  InterlinearStudio *st = (InterlinearStudio *) d;
  if (!st) return;
  if (st->book_nums) g_array_free (st->book_nums, TRUE);
  if (st->ver_ids) g_array_free (st->ver_ids, TRUE);
  g_free (st);
}

static void interlinear_load_chapter (InterlinearStudio *st) {
  guint bidx = gtk_drop_down_get_selected (GTK_DROP_DOWN (st->drop_book));
  gint chap = gtk_spin_button_get_value_as_int (GTK_SPIN_BUTTON (st->spin_chap));
  guint v1idx = gtk_drop_down_get_selected (GTK_DROP_DOWN (st->drop_v1));
  guint v2idx = gtk_drop_down_get_selected (GTK_DROP_DOWN (st->drop_v2));
  gint bnum, v1_id, v2_id;
  GtkWidget *child;
  GdaDataModel *m = NULL;
  GError *err = NULL;

  if (!st->book_nums || bidx >= st->book_nums->len) return;
  if (!st->ver_ids || v1idx >= st->ver_ids->len || v2idx >= st->ver_ids->len) return;

  bnum = g_array_index (st->book_nums, gint, bidx);
  v1_id = g_array_index (st->ver_ids, gint, v1idx);
  v2_id = g_array_index (st->ver_ids, gint, v2idx);

  while ((child = gtk_widget_get_first_child (st->list_box)) != NULL)
    gtk_box_remove (GTK_BOX (st->list_box), child);

  g_autofree gchar *sql = g_strdup_printf (
    "SELECT a.vNumber, a.vText, b.vText FROM bible a "
    "LEFT JOIN bible b ON a.bNumber=b.bNumber AND a.cNumber=b.cNumber AND a.vNumber=b.vNumber AND b.version_id=%d "
    "WHERE a.bNumber=%d AND a.cNumber=%d AND a.version_id=%d ORDER BY a.vNumber;",
    v2_id, bnum, chap, v1_id);

  m = gda_connection_execute_select_command (g_orm_context_get_conn (tools_context_get_default ()), sql, &err);
  if (m) {
    int rows = gda_data_model_get_n_rows (m);
    for (int r = 0; r < rows; r++) {
      const GValue *vv = gda_data_model_get_value_at (m, 0, r, &err);
      const GValue *vh = gda_data_model_get_value_at (m, 1, r, &err);
      const GValue *vp = gda_data_model_get_value_at (m, 2, r, &err);
      guint vnum = (vv && G_VALUE_HOLDS_INT (vv)) ? (guint) g_value_get_int (vv) : (guint) (r + 1);
      const gchar *ht = (vh && G_VALUE_HOLDS_STRING (vh)) ? g_value_get_string (vh) : "";
      const gchar *pt = (vp && G_VALUE_HOLDS_STRING (vp)) ? g_value_get_string (vp) : "";
      gtk_box_append (GTK_BOX (st->list_box), build_interlinear_verse_card (vnum, ht, pt));
    }
    g_object_unref (m);
  }
  if (err) g_error_free (err);
}

static void on_interlinear_reload_clicked (GtkButton *b, gpointer d) {
  interlinear_load_chapter ((InterlinearStudio *) d);
}

static void open_interlinear_study_window (GtkWidget *parent_widget) {
  InterlinearStudio *st = g_new0 (InterlinearStudio, 1);
  GtkWidget *win = adw_window_new ();
  GtkWidget *tb = adw_toolbar_view_new ();
  GtkWidget *hb = adw_header_bar_new ();
  GtkWidget *ctrl = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 6);
  GtkStringList *blist = gtk_string_list_new (NULL);
  GtkStringList *vlist1 = gtk_string_list_new (NULL);
  GtkStringList *vlist2 = gtk_string_list_new (NULL);
  GtkWidget *btn_go = gtk_button_new_with_label ("Intercalar");
  GtkWidget *sc = gtk_scrolled_window_new ();
  GtkRoot *root = gtk_widget_get_root (parent_widget);
  GdaDataModel *mb = NULL, *mv = NULL;
  GError *err = NULL;
  guint sel_heb = 0, sel_alm = 0;

  ensure_interlinear_css ();
  st->book_nums = g_array_new (FALSE, FALSE, sizeof (gint));
  st->ver_ids = g_array_new (FALSE, FALSE, sizeof (gint));

  gtk_window_set_title (GTK_WINDOW (win), "Estudo Intercalado — Bíblia Hebraica & Almeida");
  gtk_window_set_default_size (GTK_WINDOW (win), 920, 680);
  if (GTK_IS_WINDOW (root)) gtk_window_set_transient_for (GTK_WINDOW (win), GTK_WINDOW (root));
  g_object_set_data_full (G_OBJECT (win), "interlinear-studio", st, interlinear_studio_free);

  mb = gda_connection_execute_select_command (g_orm_context_get_conn (tools_context_get_default ()),
    "SELECT bNumber, bName FROM bibleRef WHERE locale LIKE 'pt%' AND bNumber <= 39 ORDER BY bNumber;", &err);
  if (mb) {
    for (int r = 0; r < gda_data_model_get_n_rows (mb); r++) {
      const GValue *vn = gda_data_model_get_value_at (mb, 0, r, &err);
      const GValue *vm = gda_data_model_get_value_at (mb, 1, r, &err);
      if (vn && vm && G_VALUE_HOLDS_INT (vn) && G_VALUE_HOLDS_STRING (vm)) {
        gint bn = g_value_get_int (vn);
        g_array_append_val (st->book_nums, bn);
        gtk_string_list_append (blist, g_value_get_string (vm));
      }
    }
    g_object_unref (mb);
  }

  mv = gda_connection_execute_select_command (g_orm_context_get_conn (tools_context_get_default ()),
    "SELECT id, version FROM bibleVersion ORDER BY id;", &err);
  if (mv) {
    for (int r = 0; r < gda_data_model_get_n_rows (mv); r++) {
      const GValue *vi = gda_data_model_get_value_at (mv, 0, r, &err);
      const GValue *vv = gda_data_model_get_value_at (mv, 1, r, &err);
      if (vi && vv && G_VALUE_HOLDS_INT (vi) && G_VALUE_HOLDS_STRING (vv)) {
        gint id = g_value_get_int (vi);
        const gchar *name = g_value_get_string (vv);
        g_array_append_val (st->ver_ids, id);
        gtk_string_list_append (vlist1, name);
        gtk_string_list_append (vlist2, name);
        if (g_strrstr (name, "hebraica") || g_strrstr (name, "Hebraica")) sel_heb = (guint) r;
        if (g_strrstr (name, "Nova Almeida Atualizada") || g_strrstr (name, "Almeida")) sel_alm = (guint) r;
      }
    }
    g_object_unref (mv);
  }

  st->drop_book = gtk_drop_down_new (G_LIST_MODEL (blist), NULL);
  st->spin_chap = gtk_spin_button_new_with_range (1, 150, 1);
  st->drop_v1 = gtk_drop_down_new (G_LIST_MODEL (vlist1), NULL);
  st->drop_v2 = gtk_drop_down_new (G_LIST_MODEL (vlist2), NULL);
  gtk_drop_down_set_selected (GTK_DROP_DOWN (st->drop_v1), sel_heb);
  gtk_drop_down_set_selected (GTK_DROP_DOWN (st->drop_v2), sel_alm);

  gtk_widget_set_margin_start (ctrl, 12); gtk_widget_set_margin_end (ctrl, 12);
  gtk_widget_set_margin_top (ctrl, 6); gtk_widget_set_margin_bottom (ctrl, 6);
  gtk_box_append (GTK_BOX (ctrl), st->drop_book);
  gtk_box_append (GTK_BOX (ctrl), st->spin_chap);
  gtk_box_append (GTK_BOX (ctrl), st->drop_v1);
  gtk_box_append (GTK_BOX (ctrl), st->drop_v2);
  gtk_widget_add_css_class (btn_go, "suggested-action");
  g_signal_connect (btn_go, "clicked", G_CALLBACK (on_interlinear_reload_clicked), st);
  gtk_box_append (GTK_BOX (ctrl), btn_go);

  adw_toolbar_view_add_top_bar (ADW_TOOLBAR_VIEW (tb), hb);
  adw_toolbar_view_add_top_bar (ADW_TOOLBAR_VIEW (tb), ctrl);

  st->list_box = gtk_box_new (GTK_ORIENTATION_VERTICAL, 6);
  gtk_widget_add_css_class (sc, "interlinear-page");
  gtk_scrolled_window_set_child (GTK_SCROLLED_WINDOW (sc), st->list_box);
  adw_toolbar_view_set_content (ADW_TOOLBAR_VIEW (tb), sc);

  interlinear_load_chapter (st);
  adw_window_set_content (ADW_WINDOW (win), tb);
  gtk_window_present (GTK_WINDOW (win));
}
#endif
