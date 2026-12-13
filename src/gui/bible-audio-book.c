#include <signal.h>
/* bible-audio-book.c
 *
 * Copyright 2026 https://gitlab.com
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU Affero General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU Affero General Public License for more details.
 *
 * You should have received a copy of the GNU Affero General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
#include "config.h"
#include "bible-audio-book.h"

#include "../models/bibleBook.h"

#include <gst/gst.h>

#include "../tools/tools_locale.h"
#include "../tools/database.h"

static GPid piper_pid = 0;
static gint current_reading_chapter = 1;

static void
stop_piper_playback (void)
{
  if (piper_pid > 0) {
    kill (piper_pid, SIGKILL);
    g_spawn_close_pid (piper_pid);
    piper_pid = 0;
  }
  g_spawn_command_line_async ("pkill -9 -f 'piper|pw-play|aplay'", NULL);
}

static gchar*
find_selected_text_in_widget (GtkWidget *widget)
{
  if (widget == NULL) return NULL;
  if (GTK_IS_TEXT_VIEW (widget)) {
    GtkTextBuffer *buf = gtk_text_view_get_buffer (GTK_TEXT_VIEW (widget));
    GtkTextIter start, end;
    if (gtk_text_buffer_get_selection_bounds (buf, &start, &end)) {
      gchar *sel = gtk_text_buffer_get_text (buf, &start, &end, FALSE);
      if (sel != NULL && *g_strstrip (sel) != '\0') {
        return sel;
      }
      g_free (sel);
    }
  }
  for (GtkWidget *child = gtk_widget_get_first_child (widget);
       child != NULL;
       child = gtk_widget_get_next_sibling (child)) {
    gchar *found = find_selected_text_in_widget (child);
    if (found != NULL) return found;
  }
  return NULL;
}

static gboolean
is_active_bible_hebrew (void)
{
  GSettings *vs = g_settings_new ("org.temple.Bible");
  gint cur_vid = g_settings_get_int (vs, "locale-version");
  g_object_unref (vs);

  g_autofree gchar *db_v = tools_database_get_caminho_db_final ();
  g_autofree gchar *q_ver = g_strdup_printf (
    "sqlite3 \"%s\" \"SELECT lower(version || ' ' || locale) FROM bibleVersion WHERE id=%d;\"",
    db_v, cur_vid
  );
  g_autofree gchar *ver_info = NULL;
  if (g_spawn_command_line_sync (q_ver, &ver_info, NULL, NULL, NULL) && ver_info != NULL) {
    if (strstr (ver_info, "hebraic") != NULL ||
        strstr (ver_info, "hebrew") != NULL ||
        strstr (ver_info, "bhs") != NULL ||
        strstr (ver_info, "tanakh") != NULL ||
        strstr (ver_info, "westminster") != NULL ||
        strstr (ver_info, " he") != NULL) {
      return TRUE;
    }
  }
  return FALSE;
}

static gboolean
speak_with_embedded_piper (const gchar *text)
{
  if (text == NULL || *text == '\0') return FALSE;
  stop_piper_playback ();

  const gchar *base_dir = "/usr/share/bible/tts";
  if (!g_file_test (base_dir, G_FILE_TEST_IS_DIR))
    base_dir = "/usr/local/share/bible/tts";

  g_autofree gchar *tmp_txt = NULL;
  gint fd = g_file_open_tmp ("bible_tts_XXXXXX.txt", &tmp_txt, NULL);
  if (fd < 0) return FALSE;
  close (fd);
  g_file_set_contents (tmp_txt, text, -1, NULL);

  g_autofree gchar *cmd = NULL;

  if (is_active_bible_hebrew ()) {
    cmd = g_strdup_printf (
      "sh -c 'espeak-ng --path=\"%s\" -v he -s 135 -f \"%s\" --stdout | (pw-play - 2>/dev/null || paplay 2>/dev/null || aplay 2>/dev/null) ; rm -f \"%s\"'",
      base_dir, tmp_txt, tmp_txt
    );
  } else {
    g_autofree gchar *piper_bin = g_build_filename (base_dir, "bin", "piper", NULL);
    g_autofree gchar *voice_onnx = g_build_filename (base_dir, "voice", "pt_BR-faber-medium.onnx", NULL);

    if (!g_file_test (piper_bin, G_FILE_TEST_IS_EXECUTABLE) || !g_file_test (voice_onnx, G_FILE_TEST_EXISTS)) {
      unlink (tmp_txt);
      return FALSE;
    }

    cmd = g_strdup_printf (
      "sh -c 'cat \"%s\" | LD_LIBRARY_PATH=\"%s/bin\" \"%s\" --model \"%s\" --output_raw | (pw-play --raw --rate=22050 --channels=1 --format=s16 - 2>/dev/null || paplay --raw --rate=22050 --channels=1 --format=s16le 2>/dev/null || aplay -r 22050 -f S16_LE -c 1 -t raw - 2>/dev/null) ; rm -f \"%s\"'",
      tmp_txt, base_dir, piper_bin, voice_onnx, tmp_txt
    );
  }

  gchar **argv = NULL;
  if (g_shell_parse_argv (cmd, NULL, &argv, NULL)) {
    if (g_spawn_async (NULL, argv, NULL, G_SPAWN_SEARCH_PATH, NULL, NULL, &piper_pid, NULL)) {
      g_strfreev (argv);
      return TRUE;
    }
    g_strfreev (argv);
  }
  return FALSE;
}

struct _BibleAudioBook {
  AdwBin parent_instance;

  // Componentes mapeados da UI (XML)
  AdwComboRow *combo_chapters;
  GtkLabel    *lbl_current_time;
  GtkLabel    *lbl_time_total;
  GtkScale    *scale_progress;
  GtkAdjustment *adj_progress;
  GtkButton   *btn_rewind;
  GtkButton   *btn_back;
  GtkButton   *btn_play_pause;
  GtkButton   *btn_next;
  GtkVolumeButton *btn_volume;

  // Backend de Mídia
  //GtkMediaStream *stream;
  //gulong notify_position_id;
  //gulong notify_duration_id;
  //gulong notify_playing_id;
  //gulong notify_ended_id;

  GstElement *pipeline;           // O motor de áudio
  GstBus     *bus;                // Monitorador de eventos (como fim do áudio)
  guint       progresso_timer_id; // Temporizador para atualizar a UI

  Book *book;

  gchar *last_file;
};

G_DEFINE_TYPE (BibleAudioBook, bible_audio_book, ADW_TYPE_BIN)

enum
{
  PROP_NONE,
  PROP_MODELS_BOOK
};

static gchar* bible_audio_book_get_dir (BibleAudioBook *audiobook);
static void on_progresso_slider_changed (GtkAdjustment *adj, BibleAudioBook *self);

static void update_label_time (GtkLabel *label, int64_t microsegundos) ;

static void
bible_audio_book_set_property (GObject      *object,
                            guint         prop_id,
                            const GValue *value,
                            GParamSpec   *pspec)
{
  BibleAudioBook *audiobook = BIBLE_AUDIO_BOOK (object);

  switch (prop_id)
    {
    case PROP_MODELS_BOOK:
      {
        bible_audio_book_set_book (audiobook, BIBLE_BOOK ( g_value_get_object (value) ));
        // audiobook->book = g_value_get_object (value);
        // g_object_notify_by_pspec (G_OBJECT (editor), pspec);
      }
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

static void
bible_audio_book_get_property (GObject    *object,
                               guint       prop_id,
                               GValue     *value,
                               GParamSpec *pspec)
{
  BibleAudioBook *audiobook = BIBLE_AUDIO_BOOK (object);

  switch (prop_id)
    {
    case PROP_MODELS_BOOK:
      g_value_set_object (value, BIBLE_BOOK ( audiobook->book ) );
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
    }
}

// Temporizador que roda a cada 250ms para sincronizar a interface conforme a música toca
static gboolean
update_progress_ui (gpointer user_data) {
  BibleAudioBook *self;

  gint64 posicao_ns = 0;
  gint64 duracao_ns = 0;

  g_return_val_if_fail (user_data!=NULL, G_SOURCE_REMOVE);

  if (!BIBLE_IS_AUDIO_BOOK (user_data))
    return G_SOURCE_REMOVE;

  self = BIBLE_AUDIO_BOOK (user_data);

  if (!self->pipeline) return G_SOURCE_REMOVE;


  // Consulta a posição e duração atual em nanossegundos
  if (gst_element_query_position (self->pipeline, GST_FORMAT_TIME, &posicao_ns) &&
    gst_element_query_duration (self->pipeline, GST_FORMAT_TIME, &duracao_ns)) {

    // O seu código original trabalha com microssegundos para as labels e slider
    int64_t posicao_us = posicao_ns / 1000;
    int64_t duracao_us = duracao_ns / 1000;

    if (duracao_us > 0) {
      // Atualiza o limite máximo do slider se ele tiver mudado
      if (gtk_adjustment_get_upper (self->adj_progress) != (double)duracao_us) {
        gtk_adjustment_set_upper (self->adj_progress, (double)duracao_us);
        update_label_time (self->lbl_time_total, duracao_us);
      }
    }

    // Bloqueia temporariamente o sinal para não criar loop infinito enquanto arrasta o slider
    g_signal_handlers_block_by_func (self->adj_progress, G_CALLBACK (on_progresso_slider_changed), self);
    gtk_adjustment_set_value (self->adj_progress, (double)posicao_us);
    g_signal_handlers_unblock_by_func (self->adj_progress, G_CALLBACK (on_progresso_slider_changed), self);

    update_label_time (self->lbl_current_time, posicao_us);
  }

  return G_SOURCE_CONTINUE;
}

static void
on_btn_back_clicked (GtkButton *btn, BibleAudioBook *self) {
  guint atual = adw_combo_row_get_selected (self->combo_chapters);
  if (atual > 0) {
    adw_combo_row_set_selected (self->combo_chapters, atual - 1);
  }
}

static void
on_btn_next_clicked (GtkButton *btn, BibleAudioBook *self) {
  guint atual = adw_combo_row_get_selected (self->combo_chapters);
  GListModel *modelo = adw_combo_row_get_model (self->combo_chapters);

  if (modelo != NULL) {
    guint total_itens = g_list_model_get_n_items (modelo);
    if (atual < total_itens - 1) {
      adw_combo_row_set_selected (self->combo_chapters, atual + 1);
    }
  }
}
// Callback do barramento do GStreamer para detectar quando o áudio termina (EOS)
static GstBusSyncReply
on_bus_message (GstBus *bus, GstMessage *message, gpointer user_data) {
  BibleAudioBook *self = BIBLE_AUDIO_BOOK (user_data);

  // Se a música realmente terminou (End of Stream)
  if (GST_MESSAGE_TYPE (message) == GST_MESSAGE_EOS) {
    // Como o GStreamer roda em outra thread, usamos g_idle_add para interagir com o GTK com segurança
    g_idle_add ((GSourceFunc)on_btn_next_clicked, self);
  }
  return GST_BUS_PASS;
}

// Converte microssegundos para uma string formatada MM:SS
static void
update_label_time (GtkLabel *label, int64_t microsegundos) {
  int64_t total_segundos = microsegundos / 1000000;
  int64_t minutos = total_segundos / 60;
  int64_t segundos = total_segundos % 60;

  g_autofree char *texto = g_strdup_printf ("%02" G_GINT64_FORMAT ":%02" G_GINT64_FORMAT, minutos, segundos);
  gtk_label_set_text (label, texto);
}

// Trata o evento de arrastar/clicar na barra de progresso
static void
on_progresso_slider_changed (GtkAdjustment *adj, BibleAudioBook *self) {
  if (self->pipeline) {
    double valor_microssegundos = gtk_adjustment_get_value (adj);
    // Converte microssegundos de volta para nanossegundos para o GStreamer realizar o Seek
    int64_t posicao_nanossegundos = (int64_t)valor_microssegundos * 1000;

    gst_element_seek_simple (self->pipeline, GST_FORMAT_TIME,
                             GST_SEEK_FLAG_FLUSH | GST_SEEK_FLAG_KEY_UNIT,
                             posicao_nanossegundos);
  }
}

// Alterna entre Play e Pause ao clicar no botão central
static void
on_btn_play_pause_clicked (GtkButton *btn, BibleAudioBook *self) {
  if (piper_pid > 0) {
    gboolean still_running = (kill (piper_pid, 0) == 0);
    stop_piper_playback ();
    gtk_button_set_icon_name (self->btn_play_pause, "media-playback-start-symbolic");
    if (still_running)
      return;
  }

  /* 1. Verifica se há texto selecionado na tela de leitura */
  GtkRoot *root = gtk_widget_get_root (GTK_WIDGET (self));
  if (root != NULL && GTK_IS_WIDGET (root)) {
    g_autofree gchar *selected_txt = find_selected_text_in_widget (GTK_WIDGET (root));
    if (selected_txt != NULL && *selected_txt != '\0') {
      if (speak_with_embedded_piper (selected_txt)) {
        gtk_button_set_icon_name (self->btn_play_pause, "media-playback-pause-symbolic");
        return;
      }
    }
  }

  /* 2. Se nada estiver selecionado, lê o capítulo inteiro atual do banco SQLite */
  {
    guint bnum = 0;
    const gchar *bname = "";
    gint chap = current_reading_chapter > 0 ? current_reading_chapter : 1;

    if (self->book != NULL) {
      bnum = bible_book_get_bNumber (self->book);
      bname = bible_book_get_bName (self->book);
    } else {
      g_autofree gchar *db_c = tools_database_get_caminho_db_final ();
      g_autofree gchar *q_c = g_strdup_printf ("sqlite3 \"%s\" \"SELECT bNumber || '|' || cNumber FROM cacheTab ORDER BY ROWID DESC LIMIT 1;\"", db_c);
      g_autofree gchar *c_out = NULL;
      if (g_spawn_command_line_sync (q_c, &c_out, NULL, NULL, NULL) && c_out != NULL && strchr (c_out, '|') != NULL) {
        gchar **parts = g_strsplit (g_strstrip (c_out), "|", 2);
        bnum = (guint) atoi (parts[0]);
        chap = atoi (parts[1]);
        g_strfreev (parts);
      }
    }

    if (bnum > 0) {

    GSettings *tmp_s = g_settings_new ("org.temple.Bible");
    gint vid = g_settings_get_int (tmp_s, "locale-version");
    g_object_unref (tmp_s);

    g_autofree gchar *db_f = tools_database_get_caminho_db_final ();
    g_autofree gchar *sql_cmd = g_strdup_printf (
      "sqlite3 \"%s\" \"SELECT group_concat(vText, ' ') FROM (SELECT vText FROM bible WHERE bNumber=%u AND cNumber=%d AND version_id=%d ORDER BY vNumber);\"",
      db_f, bnum, chap, vid
    );
    g_autofree gchar *out = NULL;
    if (g_spawn_command_line_sync (sql_cmd, &out, NULL, NULL, NULL) && out != NULL && *g_strstrip (out) != '\0') {
      g_autofree gchar *full_text = g_strdup_printf ("%s, capítulo %d. %s", bname ? bname : "", chap, g_strstrip (out));
      if (speak_with_embedded_piper (full_text)) {
        gtk_button_set_icon_name (self->btn_play_pause, "media-playback-pause-symbolic");
        return;
      }
    }
    }
  }
}

static void
on_capitulo_changed (AdwComboRow *row, GParamSpec *pspec, BibleAudioBook *self) {
  guint selecionado = adw_combo_row_get_selected (row);
  GListModel *modelo = adw_combo_row_get_model (row);
  gpointer item;
  const char *texto_selecionado;
  gchar *audiobook_dir;
  g_autofree char *nome_arquivo=NULL;

  g_autofree gchar *uri=NULL;
  double vol;

  if (modelo == NULL) return;

  item = g_list_model_get_item (modelo, selecionado);
  if (item == NULL) return;

  texto_selecionado = gtk_string_object_get_string (GTK_STRING_OBJECT (item));
  g_object_unref (item);

  audiobook_dir = bible_audio_book_get_dir (self);
  nome_arquivo = g_strdup_printf ("%s/%s", audiobook_dir, texto_selecionado);
  g_free (audiobook_dir);

  if (self->last_file && (g_strcmp0(nome_arquivo, self->last_file) == 0)) {
    return;
  }

  g_free (self->last_file);
  self->last_file = g_strdup (nome_arquivo);

  // --- LIMPEZA E DESALOCAÇÃO DO MOTOR ANTERIOR ---
  if (self->progresso_timer_id > 0) {
    g_source_remove (self->progresso_timer_id);
    self->progresso_timer_id = 0;
  }

  if (self->pipeline) {
    gst_element_set_state (self->pipeline, GST_STATE_NULL);
    if (self->bus) {
        gst_bus_set_sync_handler (self->bus, NULL, NULL, NULL);
        g_clear_object (&self->bus);
    }
    g_clear_pointer (&self->pipeline, gst_object_unref);
  }

#ifdef DEBUG
  g_print ("Carregando via GStreamer estável: %s\n", nome_arquivo);
#endif
  // Criamos o elemento "playbin" clássico. Ele ignora o decodebin3 quebrado do Flatpak! [1]
  self->pipeline = gst_element_factory_make ("playbin", "audio-player");

  if (!self->pipeline) {
    g_warning ("Erro crítico: Não foi possível carregar o backend playbin.\n");
    return;
  }

  // Configura a URI do arquivo
  uri = g_filename_to_uri (nome_arquivo, NULL, NULL);
  g_object_set (GST_OBJECT (self->pipeline), "uri", uri, NULL);

  // Configura o volume inicial baseado no GtkVolumeButton
  vol = gtk_scale_button_get_value (GTK_SCALE_BUTTON (self->btn_volume));
  g_object_set (GST_OBJECT (self->pipeline), "volume", vol, NULL);

  // Escuta os eventos do pipeline (para saber quando a faixa acaba)
  self->bus = gst_element_get_bus (self->pipeline);
  gst_bus_set_sync_handler (self->bus, on_bus_message, self, NULL);

  // 1. Verifica qual ícone o botão Play/Pause está exibindo atualmente na tela
  // 2. Se o usuário passou de faixa (pelas setas ou combo) E já estava ouvindo,
  // ou se a faixa mudou automaticamente porque o capítulo anterior terminou:
  if ( g_strcmp0 (gtk_button_get_icon_name (self->btn_play_pause), "media-playback-pause-symbolic") == 0 ) {
    // Inicia tocando o próximo capítulo direto
    gst_element_set_state (self->pipeline, GST_STATE_PLAYING);
  } else {
    // Caso contrário, carrega o áudio em background mas fica em PAUSE esperando o clique do usuário
    gst_element_set_state (self->pipeline, GST_STATE_PAUSED);
  }

  // O timer continua rodando para atualizar o tempo total (duração) do novo capítulo na tela
  self->progresso_timer_id = g_timeout_add (250, update_progress_ui, self);


  // Inicia o timer para atualizar as labels e o slider na tela a cada 250ms
  //self->progresso_timer_id = g_timeout_add (250, update_progress_ui, self);
}

// Recua 10 segundos no Audiobook ao clicar no botão Voltar
static void
on_btn_rewind_clicked (GtkButton *btn, BibleAudioBook *self) {
  if (self->pipeline) {
    gint64 posicao_ns = 0;
    if (gst_element_query_position (self->pipeline, GST_FORMAT_TIME, &posicao_ns)) {
      // 10 segundos em nanossegundos = 10 * 1.000.000.000
      gint64 nova_posicao_ns = posicao_ns - (10 * GST_SECOND);
      if (nova_posicao_ns < 0) nova_posicao_ns = 0;

      gst_element_seek_simple (self->pipeline, GST_FORMAT_TIME,
                               GST_SEEK_FLAG_FLUSH | GST_SEEK_FLAG_KEY_UNIT,
                               nova_posicao_ns);
    }
  }
}

// Controla o volume geral do stream de áudio
static void
on_volume_changed (GtkVolumeButton *btn, double volume, BibleAudioBook *self) {
  if (self->pipeline) {
    g_object_set (GST_OBJECT (self->pipeline), "volume", volume, NULL);
  }
}

// Chamado automaticamente ao destruir o widget da tela (Evita vazamentos de memória)
static void
bible_audio_book_dispose (GObject *object) {
  BibleAudioBook *self = BIBLE_AUDIO_BOOK (object);

  if (self->progresso_timer_id > 0) {
    g_source_remove (self->progresso_timer_id);
    self->progresso_timer_id=0;
  }

  if (self->pipeline) {
    gst_element_set_state (self->pipeline, GST_STATE_NULL);
    if (self->bus) {
        gst_bus_set_sync_handler (self->bus, NULL, NULL, NULL);
        g_clear_object (&self->bus);
    }
    g_clear_pointer (&self->pipeline, gst_object_unref);
  }

  g_free (self->last_file);

  G_OBJECT_CLASS (bible_audio_book_parent_class)->dispose (object);
}
/*
static void
on_widget_destroyed (GtkWidget *widget, gpointer user_data)
{
    BibleAudioBook *self = BIBLE_AUDIO_BOOK (widget);
    bible_audio_book_dispose (G_OBJECT (self));
}
*/

static void bible_audio_book_class_init (BibleAudioBookClass *klass) {
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  GtkWidgetClass *widget_class = GTK_WIDGET_CLASS (klass);

  object_class->dispose = bible_audio_book_dispose;
  object_class->set_property = bible_audio_book_set_property;
  object_class->get_property = bible_audio_book_get_property;

  gtk_widget_class_set_template_from_resource (widget_class, APPLICATION_PATH"bible-audio-book.ui");

  gtk_widget_class_bind_template_child (widget_class, BibleAudioBook, combo_chapters);
  gtk_widget_class_bind_template_child (widget_class, BibleAudioBook, lbl_current_time);
  gtk_widget_class_bind_template_child (widget_class, BibleAudioBook, lbl_time_total);
  gtk_widget_class_bind_template_child (widget_class, BibleAudioBook, scale_progress);
  gtk_widget_class_bind_template_child (widget_class, BibleAudioBook, adj_progress);
  gtk_widget_class_bind_template_child (widget_class, BibleAudioBook, btn_rewind);
  gtk_widget_class_bind_template_child (widget_class, BibleAudioBook, btn_back);
  gtk_widget_class_bind_template_child (widget_class, BibleAudioBook, btn_play_pause);
  gtk_widget_class_bind_template_child (widget_class, BibleAudioBook, btn_next);
  gtk_widget_class_bind_template_child (widget_class, BibleAudioBook, btn_volume);

  // gtk_widget_class_install_action (widget_class, "audiobook_play_pause", NULL, (GtkWidgetActionActivateFunc) audiobook_play_pause);


  /**
   * Book:book:
   *
   * The book.
   */
  g_object_class_install_property (object_class, PROP_MODELS_BOOK,
                                     g_param_spec_object ("book", NULL, NULL,
                                                           BIBLE_TYPE_BOOK,
                                                           G_PARAM_READWRITE));
}

static void bible_audio_book_init (BibleAudioBook *self) {
  gtk_widget_init_template (GTK_WIDGET (self));
  self->pipeline = NULL;
  self->bus = NULL;
  self->progresso_timer_id = 0;
  self->last_file = NULL;
  g_signal_connect (self->combo_chapters, "notify::selected", G_CALLBACK (on_capitulo_changed), self);
  g_signal_connect (self->adj_progress, "value-changed", G_CALLBACK (on_progresso_slider_changed), self);
  g_signal_connect (self->btn_play_pause, "clicked", G_CALLBACK (on_btn_play_pause_clicked), self);
  g_signal_connect (self->btn_rewind, "clicked", G_CALLBACK (on_btn_rewind_clicked), self);
  g_signal_connect (self->btn_back, "clicked", G_CALLBACK (on_btn_back_clicked), self);
  g_signal_connect (self->btn_next, "clicked", G_CALLBACK (on_btn_next_clicked), self);
  g_signal_connect (self->btn_volume, "value-changed", G_CALLBACK (on_volume_changed), self);

  //g_signal_connect (self, "destroy", G_CALLBACK (on_widget_destroyed), NULL);
}

GtkWidget*
bible_audio_book_new (void) {
  return g_object_new (BIBLE_TYPE_AUDIO_BOOK, NULL);
}

static gchar*
bible_audio_book_get_dir (BibleAudioBook *audiobook){
  gchar *book_text;
  gchar *audiobook_dir;
  g_autofree gchar *locale = tools_locale_get_default();
  const gchar *user_data_dir = g_get_user_data_dir();
  book_text = g_strdup_printf("%d", bible_book_get_bNumber (audiobook->book) );

  audiobook_dir = g_build_filename(user_data_dir, "bible", "audiobook", locale, book_text, NULL);

  g_free (book_text);

  return audiobook_dir;
}

static void
bible_audio_book_populate_combo (BibleAudioBook *audiobook, GError **error)
{
  GFile *dir;
  GFileEnumerator *enumerator = NULL;
  GList *file_list = NULL;
  gchar *audiobook_dir;

  GFileInfo *info;

  g_autoptr(GtkStringList) list_chapter = gtk_string_list_new (NULL);

  g_return_if_fail (audiobook->book!=NULL);

  audiobook_dir = bible_audio_book_get_dir(audiobook);

  g_mkdir_with_parents(audiobook_dir, 0755);

  dir = g_file_new_for_path (audiobook_dir);

  enumerator = g_file_enumerate_children (dir,
                                          G_FILE_ATTRIBUTE_STANDARD_NAME, G_FILE_QUERY_INFO_NONE,
                                          NULL, error);

  g_free (audiobook_dir);
  if (error && *error!=NULL){
    //g_warning ("%s", error->message);
    //g_clear_error (&error);
    g_object_unref (dir);
    return;
  }

  while ( (info = g_file_enumerator_next_file (enumerator, NULL, error) ) != NULL )
  {
    const gchar *filename = g_file_info_get_name (info);

    if ( g_str_has_suffix (filename, ".mp3") ){
      file_list = g_list_append (file_list, g_strdup (filename) );
    }

    g_object_unref (info);
  }

  file_list = g_list_sort (file_list, (GCompareFunc) g_ascii_strcasecmp);

  for (GList *l = file_list; l != NULL; l = l->next){
    gtk_string_list_append (list_chapter, g_strdup(l->data) );
  }
  adw_combo_row_set_model (audiobook->combo_chapters, G_LIST_MODEL (list_chapter));

  g_list_free_full (file_list, g_free);

  g_object_unref(enumerator);
  g_object_unref (dir);
}

void
bible_audio_book_set_book (BibleAudioBook *audiobook, Book *book)
{
  GError *error = NULL;

  g_return_if_fail (audiobook!=NULL);
  //g_object_notify_by_pspec (G_OBJECT (audiobook), props[PROP_MODELS_BOOK]);
  g_object_notify (G_OBJECT (audiobook), "book");

  if (book)
    audiobook->book = g_object_ref (book);
  else{
    audiobook->book = NULL;
    return;
  }

  bible_audio_book_populate_combo (audiobook, &error);

  //on_capitulo_changed (audiobook->combo_chapters, NULL, audiobook);
}


void
bible_audio_book_set_chapter (BibleAudioBook *audiobook, gint chapter)
{
  if (chapter > 0) current_reading_chapter = chapter;
  guint n_items;
  gchar *text_search;
  GListModel *model = adw_combo_row_get_model (audiobook->combo_chapters);

  n_items = g_list_model_get_n_items (model);

  text_search = g_strdup_printf ("%s %02d.mp3", bible_book_get_bName (audiobook->book), chapter);

  for (guint i = 0; i < n_items; i++){
    // GtkStringList retorna a string diretamente com esta função
    const gchar *string_atual = gtk_string_list_get_string (GTK_STRING_LIST (model), i);

    if (string_atual && strcmp (string_atual, text_search) == 0)
    {
      // 3. Modifica a seleção do ComboRow para o índice encontrado
      adw_combo_row_set_selected (audiobook->combo_chapters, i);
      return; // Item encontrado e selecionado, fim da função
    }
  }
}

GtkButton*
bible_audio_book_get_btn_play_pause (BibleAudioBook *audiobook)
{
  g_return_val_if_fail (audiobook!=NULL, NULL);
  if (!GTK_IS_BUTTON (audiobook->btn_play_pause))
    return NULL;
  return audiobook->btn_play_pause;
}

void
bible_audio_book_action_play_pause (BibleAudioBook *self) {
  on_btn_play_pause_clicked (self->btn_play_pause, self);
}
