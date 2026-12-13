#ifndef BIBLE_NOTES_POSTIT_H
#define BIBLE_NOTES_POSTIT_H

static GtkCssProvider *postit_css_provider = NULL;

static void ensure_postit_css (void) {
  const char *css =
    ".postit-board { background-color: #EFECE6; padding: 12px; }"
    ".postit-card-0 { background-image: linear-gradient(180deg, #F8F682 0%, #EFEA65 100%); color: #1E1E1A; border-radius: 3px; box-shadow: 2px 4px 10px rgba(0,0,0,0.22); border: 1px solid rgba(180,170,50,0.35); }"
    ".postit-card-1 { background-image: linear-gradient(180deg, #C7F5A7 0%, #B1E88C 100%); color: #1A2416; border-radius: 3px; box-shadow: 2px 4px 10px rgba(0,0,0,0.20); border: 1px solid rgba(110,170,80,0.35); }"
    ".postit-card-2 { background-image: linear-gradient(180deg, #BCE6FB 0%, #A2D7F5 100%); color: #15222B; border-radius: 3px; box-shadow: 2px 4px 10px rgba(0,0,0,0.20); border: 1px solid rgba(90,150,190,0.35); }"
    ".postit-card-3 { background-image: linear-gradient(180deg, #FDE0A6 0%, #F5CC84 100%); color: #2B2012; border-radius: 3px; box-shadow: 2px 4px 10px rgba(0,0,0,0.20); border: 1px solid rgba(190,140,70,0.35); }"
    ".postit-pin-red { color: #C62828; font-size: 16px; text-shadow: 1px 2px 3px rgba(0,0,0,0.35); }"
    ".postit-pin-green { color: #2E7D32; font-size: 16px; text-shadow: 1px 2px 3px rgba(0,0,0,0.35); }"
    ".postit-editor-bg { background-image: linear-gradient(180deg, #F6F47E 0%, #ECE662 100%); color: #1A1A16; }"
    ".postit-editor-bg textview, .postit-editor-bg textview text { background-color: transparent; color: #1A1A16; font-size: 14pt; }";

  if (!postit_css_provider) {
    postit_css_provider = gtk_css_provider_new ();
    gtk_style_context_add_provider_for_display (
      gdk_display_get_default (),
      GTK_STYLE_PROVIDER (postit_css_provider),
      GTK_STYLE_PROVIDER_PRIORITY_USER
    );
    gtk_css_provider_load_from_string (postit_css_provider, css);
  }
}

typedef struct {
  guint note_id;
  gchar *ref_title;
  gchar *note_text;
  BibleHistory *history;
  GtkWidget *card_widget;
  GtkLabel *body_label;
  GtkTextBuffer *edit_buf;
  GtkWindow *editor_win;
  Verse *verse;
} PostitItemData;

static void postit_item_free (gpointer d) {
  PostitItemData *it = (PostitItemData *) d;
  if (!it) return;
  g_free (it->ref_title);
  g_free (it->note_text);
  g_free (it);
}

static void postit_delete_from_db (guint note_id) {
  GError *err = NULL;
  g_autofree gchar *sql = g_strdup_printf ("DELETE FROM bibleNote WHERE id=%u;", note_id);
  gda_connection_execute_non_select_command (g_orm_context_get_conn (tools_context_get_default ()), sql, &err);
  if (err) g_error_free (err);
}

static void postit_update_in_db (guint note_id, const gchar *new_text) {
  GError *err = NULL;
  GString *q = g_string_new ("");
  for (const gchar *p = new_text ? new_text : ""; *p; p++) {
    if (*p == '\'') g_string_append (q, "''");
    else g_string_append_c (q, *p);
  }
  g_autofree gchar *sql = g_strdup_printf ("UPDATE bibleNote SET note='%s', changeDt=datetime('now','localtime') WHERE id=%u;", q->str, note_id);
  gda_connection_execute_non_select_command (g_orm_context_get_conn (tools_context_get_default ()), sql, &err);
  if (err) g_error_free (err);
  g_string_free (q, TRUE);
}

static void on_postit_save_clicked (GtkButton *b, gpointer d) {
  PostitItemData *it = (PostitItemData *) d;
  GtkTextIter s, e;
  g_autofree gchar *txt = NULL;
  gtk_text_buffer_get_bounds (it->edit_buf, &s, &e);
  txt = gtk_text_buffer_get_text (it->edit_buf, &s, &e, FALSE);
  postit_update_in_db (it->note_id, txt);
  g_free (it->note_text);
  it->note_text = g_strdup (txt);
  if (it->body_label) gtk_label_set_text (it->body_label, txt);
  if (it->editor_win) gtk_window_close (it->editor_win);
}

static void on_postit_delete_direct (GtkButton *b, gpointer d) {
  PostitItemData *it = (PostitItemData *) d;
  postit_delete_from_db (it->note_id);
  if (it->editor_win) gtk_window_close (it->editor_win);
  if (it->card_widget) {
    GtkWidget *parent = gtk_widget_get_parent (it->card_widget);
    if (GTK_IS_FLOW_BOX_CHILD (parent)) {
      GtkWidget *fb = gtk_widget_get_parent (parent);
      if (GTK_IS_FLOW_BOX (fb)) gtk_flow_box_remove (GTK_FLOW_BOX (fb), parent);
    }
  }
}

static void on_postit_open_verse (GtkButton *b, gpointer d) {
  PostitItemData *it = (PostitItemData *) d;
  if (it->editor_win) gtk_window_close (it->editor_win);
  if (it->verse && it->history) _callback_verse_open (GTK_WIDGET (it->history), it->verse);
}

static void on_postit_close_clicked (GtkButton *b, gpointer d) {
  PostitItemData *it = (PostitItemData *) d;
  if (it->editor_win) gtk_window_close (it->editor_win);
}

static void open_postit_editor (PostitItemData *it) {
  GtkWidget *win, *vbox, *hdr, *lbl_ref, *btn_verse, *sc, *tv, *bar, *btn_close, *btn_del, *btn_save;
  GtkRoot *root;

  win = adw_window_new ();
  it->editor_win = GTK_WINDOW (win);
  gtk_window_set_title (GTK_WINDOW (win), it->ref_title ? it->ref_title : "Nota Pessoal");
  gtk_window_set_default_size (GTK_WINDOW (win), 420, 520);
  gtk_window_set_modal (GTK_WINDOW (win), TRUE);
  gtk_widget_add_css_class (win, "postit-editor-bg");

  root = it->history ? gtk_widget_get_root (GTK_WIDGET (it->history)) : NULL;
  if (GTK_IS_WINDOW (root)) gtk_window_set_transient_for (GTK_WINDOW (win), GTK_WINDOW (root));

  vbox = gtk_box_new (GTK_ORIENTATION_VERTICAL, 8);
  gtk_widget_set_margin_start (vbox, 16); gtk_widget_set_margin_end (vbox, 16);
  gtk_widget_set_margin_top (vbox, 14); gtk_widget_set_margin_bottom (vbox, 14);

  hdr = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 8);
  lbl_ref = gtk_label_new (it->ref_title ? it->ref_title : "Nota");
  gtk_label_set_xalign (GTK_LABEL (lbl_ref), 0.0);
  gtk_widget_set_hexpand (lbl_ref, TRUE);
  gtk_box_append (GTK_BOX (hdr), lbl_ref);

  btn_verse = gtk_button_new_from_icon_name ("book-open-symbolic");
  gtk_widget_set_tooltip_text (btn_verse, "Abrir versículo na Bíblia");
  gtk_widget_add_css_class (btn_verse, "flat");
  g_signal_connect (btn_verse, "clicked", G_CALLBACK (on_postit_open_verse), it);
  gtk_box_append (GTK_BOX (hdr), btn_verse);
  gtk_box_append (GTK_BOX (vbox), hdr);

  sc = gtk_scrolled_window_new ();
  gtk_widget_set_vexpand (sc, TRUE);
  tv = gtk_text_view_new ();
  gtk_text_view_set_wrap_mode (GTK_TEXT_VIEW (tv), GTK_WRAP_WORD_CHAR);
  it->edit_buf = gtk_text_view_get_buffer (GTK_TEXT_VIEW (tv));
  gtk_text_buffer_set_text (it->edit_buf, it->note_text ? it->note_text : "", -1);
  gtk_scrolled_window_set_child (GTK_SCROLLED_WINDOW (sc), tv);
  gtk_box_append (GTK_BOX (vbox), sc);

  bar = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 16);
  gtk_widget_set_halign (bar, GTK_ALIGN_CENTER);

  btn_close = gtk_button_new_from_icon_name ("window-close-symbolic");
  gtk_widget_set_tooltip_text (btn_close, "Fechar sem salvar");
  gtk_widget_add_css_class (btn_close, "circular");
  g_signal_connect (btn_close, "clicked", G_CALLBACK (on_postit_close_clicked), it);
  gtk_box_append (GTK_BOX (bar), btn_close);

  btn_del = gtk_button_new_from_icon_name ("user-trash-symbolic");
  gtk_widget_set_tooltip_text (btn_del, "Apagar nota");
  gtk_widget_add_css_class (btn_del, "circular");
  gtk_widget_add_css_class (btn_del, "destructive-action");
  g_signal_connect (btn_del, "clicked", G_CALLBACK (on_postit_delete_direct), it);
  gtk_box_append (GTK_BOX (bar), btn_del);

  btn_save = gtk_button_new_from_icon_name ("object-select-symbolic");
  gtk_widget_set_tooltip_text (btn_save, "Salvar alterações");
  gtk_widget_add_css_class (btn_save, "circular");
  gtk_widget_add_css_class (btn_save, "suggested-action");
  g_signal_connect (btn_save, "clicked", G_CALLBACK (on_postit_save_clicked), it);
  gtk_box_append (GTK_BOX (bar), btn_save);

  gtk_box_append (GTK_BOX (vbox), bar);
  adw_window_set_content (ADW_WINDOW (win), vbox);
  gtk_window_present (GTK_WINDOW (win));
}

static void on_postit_card_clicked (GtkGestureClick *g, int n_press, double x, double y, gpointer d) {
  open_postit_editor ((PostitItemData *) d);
}

static void on_postit_edit_btn_clicked (GtkButton *b, gpointer d) {
  open_postit_editor ((PostitItemData *) d);
}

static GtkWidget *create_postit_card_widget (BibleHistory *self, Note *note, Book *book, Verse *verse, guint color_idx) {
  PostitItemData *it = g_new0 (PostitItemData, 1);
  GtkWidget *card, *pin, *lbl_ref, *lbl_body, *actions, *btn_edit, *btn_del;
  GtkGesture *click;
  g_autofree gchar *cls = g_strdup_printf ("postit-card-%u", color_idx % 4);
  g_autofree gchar *ref_str = NULL;

  ensure_postit_css ();
  it->note_id = bible_note_get_id (note);
  it->note_text = g_strdup (bible_note_get_note (note) ? bible_note_get_note (note) : "");
  it->history = self;
  it->verse = verse;

  if (book != NULL)
    ref_str = g_strdup_printf ("%s %d:%d", bible_book_get_bName (book), bible_note_get_cNumber (note), bible_note_get_vNumber (note));
  else
    ref_str = g_strdup (bible_note_get_changeDt (note) ? bible_note_get_changeDt (note) : "Nota");
  it->ref_title = g_strdup (ref_str);

  card = gtk_box_new (GTK_ORIENTATION_VERTICAL, 6);
  it->card_widget = card;
  gtk_widget_set_size_request (card, 210, 210);
  gtk_widget_add_css_class (card, cls);
  gtk_widget_set_margin_start (card, 8); gtk_widget_set_margin_end (card, 8);
  gtk_widget_set_margin_top (card, 8); gtk_widget_set_margin_bottom (card, 8);
  g_object_set_data_full (G_OBJECT (card), "postit-data", it, postit_item_free);

  pin = gtk_label_new ("📌");
  gtk_widget_add_css_class (pin, (color_idx % 2 == 0) ? "postit-pin-red" : "postit-pin-green");
  gtk_widget_set_margin_top (pin, 4);
  gtk_box_append (GTK_BOX (card), pin);

  lbl_ref = gtk_label_new (NULL);
  g_autofree gchar *ref_markup = g_markup_printf_escaped ("<b>%s</b>", ref_str);
  gtk_label_set_markup (GTK_LABEL (lbl_ref), ref_markup);
  gtk_label_set_xalign (GTK_LABEL (lbl_ref), 0.0);
  gtk_widget_set_margin_start (lbl_ref, 12); gtk_widget_set_margin_end (lbl_ref, 12);
  gtk_box_append (GTK_BOX (card), lbl_ref);

  lbl_body = gtk_label_new (it->note_text);
  it->body_label = GTK_LABEL (lbl_body);
  gtk_label_set_wrap (GTK_LABEL (lbl_body), TRUE);
  gtk_label_set_lines (GTK_LABEL (lbl_body), 5);
  gtk_label_set_ellipsize (GTK_LABEL (lbl_body), PANGO_ELLIPSIZE_END);
  gtk_label_set_xalign (GTK_LABEL (lbl_body), 0.0);
  gtk_label_set_yalign (GTK_LABEL (lbl_body), 0.0);
  gtk_widget_set_vexpand (lbl_body, TRUE);
  gtk_widget_set_margin_start (lbl_body, 12); gtk_widget_set_margin_end (lbl_body, 12);
  gtk_box_append (GTK_BOX (card), lbl_body);

  actions = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 4);
  gtk_widget_set_halign (actions, GTK_ALIGN_END);
  gtk_widget_set_margin_end (actions, 6); gtk_widget_set_margin_bottom (actions, 6);

  btn_edit = gtk_button_new_from_icon_name ("document-edit-symbolic");
  gtk_widget_set_tooltip_text (btn_edit, "Editar nota");
  gtk_widget_add_css_class (btn_edit, "flat");
  g_signal_connect (btn_edit, "clicked", G_CALLBACK (on_postit_edit_btn_clicked), it);
  gtk_box_append (GTK_BOX (actions), btn_edit);

  btn_del = gtk_button_new_from_icon_name ("user-trash-symbolic");
  gtk_widget_set_tooltip_text (btn_del, "Apagar nota");
  gtk_widget_add_css_class (btn_del, "flat");
  g_signal_connect (btn_del, "clicked", G_CALLBACK (on_postit_delete_direct), it);
  gtk_box_append (GTK_BOX (actions), btn_del);
  gtk_box_append (GTK_BOX (card), actions);

  click = gtk_gesture_click_new ();
  g_signal_connect (click, "released", G_CALLBACK (on_postit_card_clicked), it);
  gtk_widget_add_controller (card, GTK_EVENT_CONTROLLER (click));

  return card;
}
#endif
