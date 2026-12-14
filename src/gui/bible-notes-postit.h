#ifndef BIBLE_NOTES_POSTIT_H
#define BIBLE_NOTES_POSTIT_H
#include <gst/gst.h>

static GtkCssProvider *postit_css_provider = NULL;

static void ensure_postit_css (void) {
  const char *css =
    ".postit-board { background-color: #EFECE6; padding: 6px; }"
    ".postit-card-0 { background-image: linear-gradient(180deg, #F8F682 0%, #EFEA65 100%); color: #1E1E1A; border-radius: 3px; box-shadow: 2px 4px 10px rgba(0,0,0,0.22); border: 1px solid rgba(180,170,50,0.35); }"
    ".postit-card-1 { background-image: linear-gradient(180deg, #C7F5A7 0%, #B1E88C 100%); color: #1A2416; border-radius: 3px; box-shadow: 2px 4px 10px rgba(0,0,0,0.20); border: 1px solid rgba(110,170,80,0.35); }"
    ".postit-card-2 { background-image: linear-gradient(180deg, #BCE6FB 0%, #A2D7F5 100%); color: #15222B; border-radius: 3px; box-shadow: 2px 4px 10px rgba(0,0,0,0.20); border: 1px solid rgba(90,150,190,0.35); }"
    ".postit-card-3 { background-image: linear-gradient(180deg, #FDE0A6 0%, #F5CC84 100%); color: #2B2012; border-radius: 3px; box-shadow: 2px 4px 10px rgba(0,0,0,0.20); border: 1px solid rgba(190,140,70,0.35); }"
    ".postit-pin-red { color: #C62828; font-size: 12px; text-shadow: 1px 2px 3px rgba(0,0,0,0.35); }"
    ".postit-pin-green { color: #2E7D32; font-size: 12px; text-shadow: 1px 2px 3px rgba(0,0,0,0.35); }"
    ".postit-editor-bg { background-image: linear-gradient(180deg, #F6F47E 0%, #ECE662 100%); color: #1A1A16; }"
    ".postit-editor-bg textview, .postit-editor-bg textview text { background-color: transparent; color: #1A1A16; font-size: 13pt; }"
    ".postit-media-frame { background-color: rgba(255,255,255,0.55); border: 1px solid rgba(0,0,0,0.16); border-radius: 8px; padding: 6px; }"
    ".postit-card-thumb { border-radius: 6px; border: 1px solid rgba(0,0,0,0.15); }";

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

static void ensure_note_media_table (void) {
  GError *err = NULL;
  gda_connection_execute_non_select_command (
    g_orm_context_get_conn (tools_context_get_default ()),
    "CREATE TABLE IF NOT EXISTS bibleNoteMedia (id INTEGER PRIMARY KEY AUTOINCREMENT, note_id INTEGER NOT NULL, media_type TEXT NOT NULL, file_path TEXT NOT NULL);",
    &err
  );
  if (err) g_error_free (err);
}

static gchar *copy_media_to_note_dir (const gchar *src_path) {
  g_autofree gchar *dir = g_build_filename (g_get_user_data_dir (), "bible", "note-media", NULL);
  g_autofree gchar *base = g_path_get_basename (src_path);
  g_autofree gchar *dest = g_strdup_printf ("%s/%" G_GINT64_FORMAT "_%s", dir, g_get_real_time (), base);
  g_autoptr(GFile) fsrc = g_file_new_for_path (src_path);
  g_autoptr(GFile) fdst = g_file_new_for_path (dest);
  g_mkdir_with_parents (dir, 0700);
  if (g_file_copy (fsrc, fdst, G_FILE_COPY_OVERWRITE, NULL, NULL, NULL, NULL))
    return g_steal_pointer (&dest);
  return g_strdup (src_path);
}

static void postit_insert_media_db (guint note_id, const gchar *mtype, const gchar *fpath) {
  GError *err = NULL;
  GString *esc = g_string_new ("");
  ensure_note_media_table ();
  for (const gchar *p = fpath ? fpath : ""; *p; p++) {
    if (*p == '\'') g_string_append (esc, "''");
    else g_string_append_c (esc, *p);
  }
  g_autofree gchar *sql = g_strdup_printf (
    "INSERT INTO bibleNoteMedia (note_id, media_type, file_path) VALUES (%u, '%s', '%s');",
    note_id, mtype, esc->str
  );
  gda_connection_execute_non_select_command (g_orm_context_get_conn (tools_context_get_default ()), sql, &err);
  if (err) g_error_free (err);
  g_string_free (esc, TRUE);
}

static void postit_delete_media_item_db (gint media_id) {
  GError *err = NULL;
  g_autofree gchar *sql = g_strdup_printf ("DELETE FROM bibleNoteMedia WHERE id=%d;", media_id);
  gda_connection_execute_non_select_command (g_orm_context_get_conn (tools_context_get_default ()), sql, &err);
  if (err) g_error_free (err);
}

typedef struct {
  guint note_id;
  gchar *ref_title;
  gchar *note_text;
  BibleHistory *history;
  GtkWidget *card_widget;
  GtkBox *card_media_box;
  GtkLabel *body_label;
  GtkTextBuffer *edit_buf;
  GtkBox *editor_media_box;
  GtkWindow *editor_win;
  Verse *verse;
  gint pending_media_type;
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
  g_autofree gchar *sql1 = g_strdup_printf ("DELETE FROM bibleNote WHERE id=%u;", note_id);
  g_autofree gchar *sql2 = g_strdup_printf ("DELETE FROM bibleNoteMedia WHERE note_id=%u;", note_id);
  ensure_note_media_table ();
  gda_connection_execute_non_select_command (g_orm_context_get_conn (tools_context_get_default ()), sql1, &err);
  if (err) { g_error_free (err); err = NULL; }
  gda_connection_execute_non_select_command (g_orm_context_get_conn (tools_context_get_default ()), sql2, &err);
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

static void refresh_postit_card_media (PostitItemData *it);
static void on_note_image_zoom_clicked (GtkGestureClick *g, int n_press, double x, double y, gpointer d) {
  GtkWidget *w = gtk_event_controller_get_widget (GTK_EVENT_CONTROLLER (g));
  const gchar *path = g_object_get_data (G_OBJECT (w), "img-path");
  if (!path || !g_file_test (path, G_FILE_TEST_EXISTS)) return;

  GtkWidget *win = adw_window_new ();
  GtkWidget *tb = adw_toolbar_view_new ();
  GtkWidget *hb = adw_header_bar_new ();
  GtkWidget *sc = gtk_scrolled_window_new ();
  GtkWidget *pic = gtk_picture_new_for_filename (path);
  GtkRoot *root = gtk_widget_get_root (w);

  gtk_window_set_title (GTK_WINDOW (win), "Imagem em Tamanho Real");
  gtk_window_set_default_size (GTK_WINDOW (win), 920, 720);
  if (GTK_IS_WINDOW (root)) gtk_window_set_transient_for (GTK_WINDOW (win), GTK_WINDOW (root));

  gtk_picture_set_can_shrink (GTK_PICTURE (pic), FALSE);
  gtk_scrolled_window_set_child (GTK_SCROLLED_WINDOW (sc), pic);
  adw_toolbar_view_add_top_bar (ADW_TOOLBAR_VIEW (tb), hb);
  adw_toolbar_view_set_content (ADW_TOOLBAR_VIEW (tb), sc);
  adw_window_set_content (ADW_WINDOW (win), tb);
  gtk_window_present (GTK_WINDOW (win));
}

typedef struct {
  GstElement *pipeline;
  GtkButton *btn;
  GtkLabel *lbl_time;
  guint timer_id;
  gboolean playing;
} NoteGstAudio;

static void note_gst_audio_free (gpointer d) {
  NoteGstAudio *a = (NoteGstAudio *) d;
  if (!a) return;
  if (a->timer_id) g_source_remove (a->timer_id);
  if (a->pipeline) {
    gst_element_set_state (a->pipeline, GST_STATE_NULL);
    gst_object_unref (a->pipeline);
  }
  g_free (a);
}

static gboolean note_gst_tick (gpointer d) {
  NoteGstAudio *a = (NoteGstAudio *) d;
  gint64 pos = 0, dur = 0;
  if (!a || !a->pipeline || !a->playing) return G_SOURCE_CONTINUE;
  if (gst_element_query_position (a->pipeline, GST_FORMAT_TIME, &pos) &&
      gst_element_query_duration (a->pipeline, GST_FORMAT_TIME, &dur) && dur > 0) {
    gint ps = (gint) (pos / GST_SECOND);
    gint ds = (gint) (dur / GST_SECOND);
    g_autofree gchar *t = g_strdup_printf ("%02d:%02d / %02d:%02d", ps / 60, ps % 60, ds / 60, ds % 60);
    if (a->lbl_time) gtk_label_set_text (a->lbl_time, t);
    if (pos >= dur - (GST_SECOND / 5)) {
      gst_element_set_state (a->pipeline, GST_STATE_READY);
      a->playing = FALSE;
      if (a->btn) gtk_button_set_icon_name (a->btn, "media-playback-start-symbolic");
    }
  }
  return G_SOURCE_CONTINUE;
}

static void on_note_gst_play_clicked (GtkButton *b, gpointer d) {
  NoteGstAudio *a = (NoteGstAudio *) d;
  if (!a || !a->pipeline) return;
  if (!a->playing) {
    gst_element_set_state (a->pipeline, GST_STATE_PLAYING);
    a->playing = TRUE;
    gtk_button_set_icon_name (b, "media-playback-pause-symbolic");
  } else {
    gst_element_set_state (a->pipeline, GST_STATE_PAUSED);
    a->playing = FALSE;
    gtk_button_set_icon_name (b, "media-playback-start-symbolic");
  }
}

static void refresh_editor_media_list (PostitItemData *it);

static void on_remove_media_btn_clicked (GtkButton *b, gpointer d) {
  PostitItemData *it = (PostitItemData *) d;
  gint mid = GPOINTER_TO_INT (g_object_get_data (G_OBJECT (b), "media-id"));
  postit_delete_media_item_db (mid);
  refresh_editor_media_list (it);
  refresh_postit_card_media (it);
}

static void refresh_editor_media_list (PostitItemData *it) {
  GtkWidget *child;
  GdaDataModel *m = NULL;
  GError *err = NULL;
  if (!it || !it->editor_media_box) return;
  while ((child = gtk_widget_get_first_child (GTK_WIDGET (it->editor_media_box))) != NULL)
    gtk_box_remove (it->editor_media_box, child);

  ensure_note_media_table ();
  g_autofree gchar *sql = g_strdup_printf ("SELECT id, media_type, file_path FROM bibleNoteMedia WHERE note_id=%u ORDER BY id;", it->note_id);
  m = gda_connection_execute_select_command (g_orm_context_get_conn (tools_context_get_default ()), sql, &err);
  if (m) {
    int rows = gda_data_model_get_n_rows (m);
    for (int r = 0; r < rows; r++) {
      const GValue *vid = gda_data_model_get_value_at (m, 0, r, &err);
      const GValue *vtp = gda_data_model_get_value_at (m, 1, r, &err);
      const GValue *vfp = gda_data_model_get_value_at (m, 2, r, &err);
      gint mid = (vid && G_VALUE_HOLDS_INT (vid)) ? g_value_get_int (vid) : 0;
      const gchar *mtp = (vtp && G_VALUE_HOLDS_STRING (vtp)) ? g_value_get_string (vtp) : "";
      const gchar *mfp = (vfp && G_VALUE_HOLDS_STRING (vfp)) ? g_value_get_string (vfp) : "";
      if (!g_file_test (mfp, G_FILE_TEST_EXISTS)) continue;

      GtkWidget *frame = gtk_box_new (GTK_ORIENTATION_VERTICAL, 4);
      GtkWidget *top = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 6);
      g_autofree gchar *bname = g_path_get_basename (mfp);
      GtkWidget *lbl = gtk_label_new (bname);
      GtkWidget *btn_rm = gtk_button_new_from_icon_name ("edit-delete-symbolic");

      gtk_widget_add_css_class (frame, "postit-media-frame");
      gtk_label_set_ellipsize (GTK_LABEL (lbl), PANGO_ELLIPSIZE_MIDDLE);
      gtk_label_set_xalign (GTK_LABEL (lbl), 0.0);
      gtk_widget_set_hexpand (lbl, TRUE);
      gtk_widget_add_css_class (btn_rm, "flat");
      g_object_set_data (G_OBJECT (btn_rm), "media-id", GINT_TO_POINTER (mid));
      g_signal_connect (btn_rm, "clicked", G_CALLBACK (on_remove_media_btn_clicked), it);
      gtk_box_append (GTK_BOX (top), lbl);
      gtk_box_append (GTK_BOX (top), btn_rm);
      gtk_box_append (GTK_BOX (frame), top);

      if (g_strcmp0 (mtp, "image") == 0) {
        GtkWidget *pic = gtk_picture_new_for_filename (mfp);
        GtkGesture *zclick = gtk_gesture_click_new ();
        gtk_picture_set_content_fit (GTK_PICTURE (pic), GTK_CONTENT_FIT_CONTAIN);
        gtk_widget_set_size_request (pic, -1, 150);
        gtk_widget_set_cursor_from_name (pic, "zoom-in");
        gtk_widget_set_tooltip_text (pic, "Clique para visualizar no tamanho real");
        g_object_set_data_full (G_OBJECT (pic), "img-path", g_strdup (mfp), g_free);
        g_signal_connect (zclick, "released", G_CALLBACK (on_note_image_zoom_clicked), NULL);
        gtk_widget_add_controller (pic, GTK_EVENT_CONTROLLER (zclick));
        gtk_box_append (GTK_BOX (frame), pic);
      } else if (g_strcmp0 (mtp, "audio") == 0) {
        NoteGstAudio *na = g_new0 (NoteGstAudio, 1);
        GtkWidget *abar = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 8);
        GtkWidget *pbtn = gtk_button_new_from_icon_name ("media-playback-start-symbolic");
        GtkWidget *tlbl = gtk_label_new ("00:00 / --:--");
        g_autofree gchar *uri = g_filename_to_uri (mfp, NULL, NULL);
        na->pipeline = gst_element_factory_make ("playbin", NULL);
        if (na->pipeline && uri) {
          g_object_set (na->pipeline, "uri", uri, "volume", 1.0, "mute", FALSE, NULL);
        }
        na->btn = GTK_BUTTON (pbtn);
        na->lbl_time = GTK_LABEL (tlbl);
        na->timer_id = g_timeout_add (400, note_gst_tick, na);
        gtk_widget_add_css_class (pbtn, "circular");
        gtk_widget_add_css_class (pbtn, "suggested-action");
        g_signal_connect (pbtn, "clicked", G_CALLBACK (on_note_gst_play_clicked), na);
        g_object_set_data_full (G_OBJECT (abar), "gst-audio", na, note_gst_audio_free);
        gtk_box_append (GTK_BOX (abar), pbtn);
        gtk_box_append (GTK_BOX (abar), tlbl);
        gtk_box_append (GTK_BOX (frame), abar);
      } else if (g_strcmp0 (mtp, "video") == 0) {
        GtkWidget *vidw = gtk_video_new_for_filename (mfp);
        gtk_video_set_autoplay (GTK_VIDEO (vidw), FALSE);
        gtk_widget_set_size_request (vidw, -1, 175);
        gtk_box_append (GTK_BOX (frame), vidw);
      }
      gtk_box_append (it->editor_media_box, frame);
    }
    g_object_unref (m);
  }
  if (err) g_error_free (err);
}

static void refresh_postit_card_media (PostitItemData *it) {
  GtkWidget *child;
  GdaDataModel *m = NULL;
  GError *err = NULL;
  if (!it || !it->card_media_box) return;
  while ((child = gtk_widget_get_first_child (GTK_WIDGET (it->card_media_box))) != NULL)
    gtk_box_remove (it->card_media_box, child);

  ensure_note_media_table ();
  g_autofree gchar *sql = g_strdup_printf ("SELECT media_type, file_path FROM bibleNoteMedia WHERE note_id=%u ORDER BY id;", it->note_id);
  m = gda_connection_execute_select_command (g_orm_context_get_conn (tools_context_get_default ()), sql, &err);
  if (m) {
    int rows = gda_data_model_get_n_rows (m);
    gboolean has_thumb = FALSE;
    GString *badges = g_string_new ("");
    for (int r = 0; r < rows; r++) {
      const GValue *vtp = gda_data_model_get_value_at (m, 0, r, &err);
      const GValue *vfp = gda_data_model_get_value_at (m, 1, r, &err);
      const gchar *mtp = (vtp && G_VALUE_HOLDS_STRING (vtp)) ? g_value_get_string (vtp) : "";
      const gchar *mfp = (vfp && G_VALUE_HOLDS_STRING (vfp)) ? g_value_get_string (vfp) : "";
      if (!g_file_test (mfp, G_FILE_TEST_EXISTS)) continue;

      if (g_strcmp0 (mtp, "image") == 0 && !has_thumb) {
        GtkWidget *pic = gtk_picture_new_for_filename (mfp);
        gtk_picture_set_content_fit (GTK_PICTURE (pic), GTK_CONTENT_FIT_COVER);
        gtk_widget_set_size_request (pic, 132, 46);
        gtk_widget_add_css_class (pic, "postit-card-thumb");
        gtk_box_append (it->card_media_box, pic);
        has_thumb = TRUE;
      } else if (g_strcmp0 (mtp, "audio") == 0) {
        g_string_append (badges, "🎵 ");
      } else if (g_strcmp0 (mtp, "video") == 0) {
        g_string_append (badges, "🎬 ");
      } else if (g_strcmp0 (mtp, "image") == 0) {
        g_string_append (badges, "🖼 ");
      }
    }
    if (badges->len > 0) {
      GtkWidget *bl = gtk_label_new (badges->str);
      gtk_label_set_xalign (GTK_LABEL (bl), 0.0);
      gtk_box_append (it->card_media_box, bl);
    }
    g_string_free (badges, TRUE);
    g_object_unref (m);
  }
  if (err) g_error_free (err);
}

static void on_note_media_file_chosen (GObject *src, GAsyncResult *res, gpointer d) {
  PostitItemData *it = (PostitItemData *) d;
  g_autoptr(GFile) file = gtk_file_dialog_open_finish (GTK_FILE_DIALOG (src), res, NULL);
  if (file) {
    g_autofree gchar *orig = g_file_get_path (file);
    if (orig) {
      g_autofree gchar *saved = copy_media_to_note_dir (orig);
      const gchar *mtype = (it->pending_media_type == 1) ? "audio" : ((it->pending_media_type == 2) ? "video" : "image");
      postit_insert_media_db (it->note_id, mtype, saved);
      refresh_editor_media_list (it);
      refresh_postit_card_media (it);
    }
  }
}

static void open_note_media_chooser (PostitItemData *it, gint mtype, const char *title, const char *filter_name, const char **patterns) {
  GtkFileDialog *dlg = gtk_file_dialog_new ();
  GtkFileFilter *flt = gtk_file_filter_new ();
  GListStore *flts = g_list_store_new (GTK_TYPE_FILE_FILTER);
  it->pending_media_type = mtype;
  gtk_file_dialog_set_title (dlg, title);
  gtk_file_filter_set_name (flt, filter_name);
  if (patterns == NULL) gtk_file_filter_add_pixbuf_formats (flt);
  else {
    for (int i = 0; patterns[i] != NULL; i++)
      gtk_file_filter_add_pattern (flt, patterns[i]);
  }
  g_list_store_append (flts, flt);
  gtk_file_dialog_set_filters (dlg, G_LIST_MODEL (flts));
  g_object_unref (flt); g_object_unref (flts);
  gtk_file_dialog_open (dlg, it->editor_win, NULL, on_note_media_file_chosen, it);
  g_object_unref (dlg);
}

static void on_btn_attach_img (GtkButton *b, gpointer d) { open_note_media_chooser ((PostitItemData *) d, 0, "Anexar Imagem na Nota", "Imagens (PNG, JPG, WebP)", NULL); }
static void on_btn_attach_aud (GtkButton *b, gpointer d) { const char *p[] = { "*.mp3", "*.ogg", "*.wav", "*.m4a", "*.flac", "*.opus", NULL }; open_note_media_chooser ((PostitItemData *) d, 1, "Anexar Áudio na Nota", "Áudios (MP3, OGG, WAV, M4A)", p); }
static void on_btn_attach_vid (GtkButton *b, gpointer d) { const char *p[] = { "*.mp4", "*.webm", "*.mkv", "*.mov", "*.avi", NULL }; open_note_media_chooser ((PostitItemData *) d, 2, "Anexar Vídeo na Nota", "Vídeos (MP4, WebM, MKV)", p); }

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
  GtkWidget *win, *vbox, *hdr, *lbl_ref, *btn_verse, *sc, *inner_box, *tv, *media_box;
  GtkWidget *attach_bar, *btn_img, *btn_aud, *btn_vid, *bar, *btn_close, *btn_del, *btn_save;
  GtkRoot *root;

  win = adw_window_new ();
  it->editor_win = GTK_WINDOW (win);
  gtk_window_set_title (GTK_WINDOW (win), it->ref_title ? it->ref_title : "Nota Pessoal");
  gtk_window_set_default_size (GTK_WINDOW (win), 460, 620);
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
  gtk_scrolled_window_set_policy (GTK_SCROLLED_WINDOW (sc), GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
  gtk_widget_set_vexpand (sc, TRUE);
  inner_box = gtk_box_new (GTK_ORIENTATION_VERTICAL, 8);

  tv = gtk_text_view_new ();
  gtk_text_view_set_wrap_mode (GTK_TEXT_VIEW (tv), GTK_WRAP_WORD_CHAR);
  gtk_widget_set_size_request (tv, -1, 130);
  it->edit_buf = gtk_text_view_get_buffer (GTK_TEXT_VIEW (tv));
  gtk_text_buffer_set_text (it->edit_buf, it->note_text ? it->note_text : "", -1);
  gtk_box_append (GTK_BOX (inner_box), tv);

  media_box = gtk_box_new (GTK_ORIENTATION_VERTICAL, 6);
  it->editor_media_box = GTK_BOX (media_box);
  refresh_editor_media_list (it);
  gtk_box_append (GTK_BOX (inner_box), media_box);

  gtk_scrolled_window_set_child (GTK_SCROLLED_WINDOW (sc), inner_box);
  gtk_box_append (GTK_BOX (vbox), sc);

  attach_bar = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 6);
  gtk_widget_set_halign (attach_bar, GTK_ALIGN_CENTER);

  btn_img = gtk_button_new_with_label ("+ Imagem");
  btn_aud = gtk_button_new_with_label ("+ Áudio");
  btn_vid = gtk_button_new_with_label ("+ Vídeo");
  g_signal_connect (btn_img, "clicked", G_CALLBACK (on_btn_attach_img), it);
  g_signal_connect (btn_aud, "clicked", G_CALLBACK (on_btn_attach_aud), it);
  g_signal_connect (btn_vid, "clicked", G_CALLBACK (on_btn_attach_vid), it);
  gtk_box_append (GTK_BOX (attach_bar), btn_img);
  gtk_box_append (GTK_BOX (attach_bar), btn_aud);
  gtk_box_append (GTK_BOX (attach_bar), btn_vid);
  gtk_box_append (GTK_BOX (vbox), attach_bar);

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

static void on_postit_card_clicked (GtkGestureClick *g, int n_press, double x, double y, gpointer d) { open_postit_editor ((PostitItemData *) d); }
static void on_postit_edit_btn_clicked (GtkButton *b, gpointer d) { open_postit_editor ((PostitItemData *) d); }

static GtkWidget *create_postit_card_widget (BibleHistory *self, Note *note, Book *book, Verse *verse, guint color_idx) {
  PostitItemData *it = g_new0 (PostitItemData, 1);
  GtkWidget *card, *pin, *lbl_ref, *lbl_body, *cmedia, *actions, *btn_edit, *btn_del;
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

  card = gtk_box_new (GTK_ORIENTATION_VERTICAL, 3);
  it->card_widget = card;
  gtk_widget_set_size_request (card, 148, 162);
  gtk_widget_add_css_class (card, cls);
  gtk_widget_set_margin_start (card, 4); gtk_widget_set_margin_end (card, 4);
  gtk_widget_set_margin_top (card, 4); gtk_widget_set_margin_bottom (card, 4);
  g_object_set_data_full (G_OBJECT (card), "postit-data", it, postit_item_free);

  pin = gtk_label_new ("📌");
  gtk_widget_add_css_class (pin, (color_idx % 2 == 0) ? "postit-pin-red" : "postit-pin-green");
  gtk_widget_set_margin_top (pin, 3);
  gtk_box_append (GTK_BOX (card), pin);

  lbl_ref = gtk_label_new (NULL);
  g_autofree gchar *ref_markup = g_markup_printf_escaped ("<b>%s</b>", ref_str);
  gtk_label_set_markup (GTK_LABEL (lbl_ref), ref_markup);
  gtk_label_set_xalign (GTK_LABEL (lbl_ref), 0.0);
  gtk_widget_set_margin_start (lbl_ref, 8); gtk_widget_set_margin_end (lbl_ref, 8);
  gtk_box_append (GTK_BOX (card), lbl_ref);

  lbl_body = gtk_label_new (it->note_text);
  it->body_label = GTK_LABEL (lbl_body);
  gtk_label_set_wrap (GTK_LABEL (lbl_body), TRUE);
  gtk_label_set_lines (GTK_LABEL (lbl_body), 3);
  gtk_label_set_ellipsize (GTK_LABEL (lbl_body), PANGO_ELLIPSIZE_END);
  gtk_label_set_xalign (GTK_LABEL (lbl_body), 0.0);
  gtk_label_set_yalign (GTK_LABEL (lbl_body), 0.0);
  gtk_widget_set_vexpand (lbl_body, TRUE);
  gtk_widget_set_margin_start (lbl_body, 8); gtk_widget_set_margin_end (lbl_body, 8);
  gtk_box_append (GTK_BOX (card), lbl_body);

  cmedia = gtk_box_new (GTK_ORIENTATION_VERTICAL, 2);
  it->card_media_box = GTK_BOX (cmedia);
  gtk_widget_set_margin_start (cmedia, 8); gtk_widget_set_margin_end (cmedia, 8);
  refresh_postit_card_media (it);
  gtk_box_append (GTK_BOX (card), cmedia);

  actions = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 4);
  gtk_widget_set_halign (actions, GTK_ALIGN_END);
  gtk_widget_set_margin_end (actions, 4); gtk_widget_set_margin_bottom (actions, 4);

  btn_edit = gtk_button_new_from_icon_name ("document-edit-symbolic");
  gtk_widget_set_tooltip_text (btn_edit, "Editar nota e anexos");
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
