/*
 * AeroPad - a Frutiger Aero styled text editor
 *
 * Build:
 *   gcc aeropad.c -o aeropad $(pkg-config --cflags --libs gtk+-3.0)
 *
 * Debian/Ubuntu deps:  sudo apt install build-essential libgtk-3-dev
 * Fedora deps:         sudo dnf install gcc gtk3-devel
 * macOS (Homebrew):    brew install gtk+3 pkg-config
 *
 * Shortcuts: Ctrl+N New, Ctrl+O Open, Ctrl+S Save, Ctrl+Shift+S Save As, Ctrl+Q Quit
 */

#include <gtk/gtk.h>

typedef struct {
    GtkWidget     *window;
    GtkWidget     *textview;
    GtkWidget     *pos_label;
    GtkWidget     *info_label;
    GtkWidget     *title_label;
    GtkTextBuffer *buffer;
    gchar         *filename;
    gboolean       modified;
} Editor;

/* ------------------------------------------------------------------ */
/*  The Aero look: sky gradient, glass panels, glossy aqua buttons     */
/* ------------------------------------------------------------------ */

static const char *AERO_CSS =
    /* Sky-to-grass backdrop */
    "window.aero, window.aero * {"
    "  font-family: 'Segoe UI', 'Frutiger', 'Myriad Pro', 'Noto Sans', 'DejaVu Sans', sans-serif;"
    "}"
    "window.aero {"
    "  background-image:"
    "    linear-gradient(to bottom, rgba(255,255,255,0.55) 0%, rgba(255,255,255,0) 35%),"
    "    linear-gradient(to bottom, #7cc8f5 0%, #47a9ec 38%, #2f93de 68%, #5fc46f 100%);"
    "}"

    /* Glass bars (toolbar + status bar) */
    ".glass {"
    "  background-image:"
    "    linear-gradient(to bottom, rgba(255,255,255,0.80) 0%, rgba(255,255,255,0.35) 48%,"
    "                               rgba(255,255,255,0.10) 52%, rgba(255,255,255,0.30) 100%);"
    "  border: 1px solid rgba(255,255,255,0.85);"
    "  border-radius: 12px;"
    "  padding: 6px 8px;"
    "  box-shadow: 0 3px 10px rgba(0,60,120,0.35), inset 0 1px 0 rgba(255,255,255,0.9);"
    "}"

    /* Title with glow */
    ".aero-title {"
    "  color: #ffffff;"
    "  font-size: 15px;"
    "  font-weight: bold;"
    "  text-shadow: 0 1px 3px rgba(0,70,140,0.9), 0 0 10px rgba(255,255,255,0.8);"
    "}"

    /* Glossy aqua pill buttons */
    "button.aqua {"
    "  color: #0b3a66;"
    "  font-weight: 600;"
    "  text-shadow: 0 1px 0 rgba(255,255,255,0.8);"
    "  padding: 4px 12px;"
    "  min-height: 24px;"
    "  border-radius: 999px;"
    "  border: 1px solid #2a7fc0;"
    "  background-color: #9fdcff;"
    "  background-image:"
    "    linear-gradient(to bottom, rgba(255,255,255,0.95) 0%, rgba(255,255,255,0.55) 49%,"
    "                               rgba(255,255,255,0.00) 50%, rgba(255,255,255,0.35) 100%);"
    "  box-shadow: 0 2px 4px rgba(0,50,100,0.45), inset 0 0 0 1px rgba(255,255,255,0.6);"
    "}"
    "button.aqua:hover {"
    "  background-color: #c4ecff;"
    "  box-shadow: 0 0 10px rgba(255,255,255,0.95), 0 2px 5px rgba(0,50,100,0.45),"
    "              inset 0 0 0 1px rgba(255,255,255,0.8);"
    "}"
    "button.aqua:active, button.aqua:checked {"
    "  background-color: #5fc7f2;"
    "  box-shadow: inset 0 2px 5px rgba(0,50,100,0.5);"
    "}"

    /* Green variant for Save */
    "button.aqua.green {"
    "  border-color: #2c8a3a;"
    "  background-color: #a6f0a8;"
    "  color: #0d4a1a;"
    "}"
    "button.aqua.green:hover { background-color: #c8f9c8; }"
    "button.aqua.green:active { background-color: #6fd873; }"

    /* Editing surface */
    ".paper-frame {"
    "  background-color: rgba(255,255,255,0.45);"
    "  border: 1px solid rgba(255,255,255,0.9);"
    "  border-radius: 14px;"
    "  padding: 6px;"
    "  box-shadow: 0 4px 14px rgba(0,60,120,0.4);"
    "}"
    "scrolledwindow.paper {"
    "  border: 1px solid #5a9fd0;"
    "  border-radius: 8px;"
    "  box-shadow: inset 0 2px 6px rgba(0,60,120,0.25);"
    "}"
    "textview.aero-text, textview.aero-text text {"
    "  background-color: #fbfeff;"
    "  background-image: linear-gradient(to bottom, #ffffff 0%, #f1f9ff 100%);"
    "  color: #123a5c;"
    "  font-family: 'Segoe UI', 'Frutiger', 'Myriad Pro', 'Noto Sans', 'DejaVu Sans', sans-serif;"
    "  font-size: 12pt;"
    "}"
    "textview.aero-text text selection {"
    "  background-color: #5ab4f0;"
    "  color: #ffffff;"
    "}"

    /* Status bar labels */
    ".status-text {"
    "  color: #0b3a66;"
    "  font-size: 11px;"
    "  text-shadow: 0 1px 0 rgba(255,255,255,0.85);"
    "}"

    /* Scrollbars as little glass tubes */
    "scrollbar slider {"
    "  min-width: 10px; min-height: 10px;"
    "  border-radius: 999px;"
    "  border: 1px solid #2a7fc0;"
    "  background-color: #8fd4ff;"
    "  background-image: linear-gradient(to bottom, rgba(255,255,255,0.9), rgba(255,255,255,0) 55%);"
    "}"
    "scrollbar slider:hover { background-color: #b5e6ff; }"
    "scrollbar trough { background-color: rgba(200,230,255,0.5); border-radius: 999px; }";

static void apply_css(void)
{
    GtkCssProvider *provider = gtk_css_provider_new();
    GError *err = NULL;
    gtk_css_provider_load_from_data(provider, AERO_CSS, -1, &err);
    if (err) {
        g_warning("CSS error: %s", err->message);
        g_error_free(err);
    }
    gtk_style_context_add_provider_for_screen(
        gdk_screen_get_default(), GTK_STYLE_PROVIDER(provider),
        GTK_STYLE_PROVIDER_PRIORITY_USER);
    g_object_unref(provider);
}

/* ------------------------------------------------------------------ */
/*  Status / title                                                     */
/* ------------------------------------------------------------------ */

static void update_title(Editor *e)
{
    gchar *base = e->filename ? g_path_get_basename(e->filename) : g_strdup("Untitled");
    gchar *title = g_strdup_printf("%s%s - AeroPad", e->modified ? "*" : "", base);
    gtk_window_set_title(GTK_WINDOW(e->window), title);
    gtk_label_set_text(GTK_LABEL(e->title_label), title);
    g_free(title);
    g_free(base);
}

static void update_status(Editor *e)
{
    GtkTextIter it;
    gtk_text_buffer_get_iter_at_mark(e->buffer, &it,
                                     gtk_text_buffer_get_insert(e->buffer));
    gchar *pos = g_strdup_printf("Ln %d, Col %d",
                                 gtk_text_iter_get_line(&it) + 1,
                                 gtk_text_iter_get_line_offset(&it) + 1);
    gtk_label_set_text(GTK_LABEL(e->pos_label), pos);
    g_free(pos);

    gchar *info = g_strdup_printf("%d lines   |   %d characters   |   UTF-8",
                                  gtk_text_buffer_get_line_count(e->buffer),
                                  gtk_text_buffer_get_char_count(e->buffer));
    gtk_label_set_text(GTK_LABEL(e->info_label), info);
    g_free(info);
}

static void on_buffer_changed(GtkTextBuffer *buf, Editor *e)
{
    (void)buf;
    e->modified = TRUE;
    update_title(e);
    update_status(e);
}

static void on_mark_set(GtkTextBuffer *buf, GtkTextIter *loc, GtkTextMark *mark, Editor *e)
{
    (void)buf; (void)loc; (void)mark;
    update_status(e);
}

/* ------------------------------------------------------------------ */
/*  File operations                                                    */
/* ------------------------------------------------------------------ */

static void show_error(Editor *e, const char *msg, const char *detail)
{
    GtkWidget *d = gtk_message_dialog_new(GTK_WINDOW(e->window),
        GTK_DIALOG_MODAL, GTK_MESSAGE_ERROR, GTK_BUTTONS_OK, "%s", msg);
    if (detail)
        gtk_message_dialog_format_secondary_text(GTK_MESSAGE_DIALOG(d), "%s", detail);
    gtk_dialog_run(GTK_DIALOG(d));
    gtk_widget_destroy(d);
}

static gboolean save_to(Editor *e, const gchar *path)
{
    GtkTextIter s, t;
    gtk_text_buffer_get_bounds(e->buffer, &s, &t);
    gchar *text = gtk_text_buffer_get_text(e->buffer, &s, &t, FALSE);

    GError *err = NULL;
    gboolean ok = g_file_set_contents(path, text, -1, &err);
    g_free(text);

    if (!ok) {
        show_error(e, "Could not save the file.", err->message);
        g_error_free(err);
        return FALSE;
    }
    g_free(e->filename);
    e->filename = g_strdup(path);
    e->modified = FALSE;
    update_title(e);
    return TRUE;
}

static gboolean do_save_as(Editor *e)
{
    GtkWidget *dlg = gtk_file_chooser_dialog_new("Save As",
        GTK_WINDOW(e->window), GTK_FILE_CHOOSER_ACTION_SAVE,
        "_Cancel", GTK_RESPONSE_CANCEL, "_Save", GTK_RESPONSE_ACCEPT, NULL);
    gtk_file_chooser_set_do_overwrite_confirmation(GTK_FILE_CHOOSER(dlg), TRUE);
    if (e->filename)
        gtk_file_chooser_set_filename(GTK_FILE_CHOOSER(dlg), e->filename);
    else
        gtk_file_chooser_set_current_name(GTK_FILE_CHOOSER(dlg), "Untitled.txt");

    gboolean ok = FALSE;
    if (gtk_dialog_run(GTK_DIALOG(dlg)) == GTK_RESPONSE_ACCEPT) {
        gchar *path = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(dlg));
        ok = save_to(e, path);
        g_free(path);
    }
    gtk_widget_destroy(dlg);
    return ok;
}

static gboolean do_save(Editor *e)
{
    return e->filename ? save_to(e, e->filename) : do_save_as(e);
}

/* Returns TRUE if it is OK to proceed (saved, discarded, or nothing to lose). */
static gboolean confirm_discard(Editor *e)
{
    if (!e->modified)
        return TRUE;

    GtkWidget *d = gtk_message_dialog_new(GTK_WINDOW(e->window),
        GTK_DIALOG_MODAL, GTK_MESSAGE_QUESTION, GTK_BUTTONS_NONE,
        "Save changes before closing?");
    gtk_message_dialog_format_secondary_text(GTK_MESSAGE_DIALOG(d),
        "Your changes will be lost if you don't save them.");
    gtk_dialog_add_buttons(GTK_DIALOG(d),
        "_Discard", GTK_RESPONSE_REJECT,
        "_Cancel",  GTK_RESPONSE_CANCEL,
        "_Save",    GTK_RESPONSE_ACCEPT, NULL);
    gtk_dialog_set_default_response(GTK_DIALOG(d), GTK_RESPONSE_ACCEPT);

    gint r = gtk_dialog_run(GTK_DIALOG(d));
    gtk_widget_destroy(d);

    if (r == GTK_RESPONSE_ACCEPT) return do_save(e);
    if (r == GTK_RESPONSE_REJECT) return TRUE;
    return FALSE;
}

static void do_new(Editor *e)
{
    if (!confirm_discard(e)) return;
    gtk_text_buffer_set_text(e->buffer, "", -1);
    g_free(e->filename);
    e->filename = NULL;
    e->modified = FALSE;
    update_title(e);
    update_status(e);
}

static void do_open(Editor *e)
{
    if (!confirm_discard(e)) return;

    GtkWidget *dlg = gtk_file_chooser_dialog_new("Open File",
        GTK_WINDOW(e->window), GTK_FILE_CHOOSER_ACTION_OPEN,
        "_Cancel", GTK_RESPONSE_CANCEL, "_Open", GTK_RESPONSE_ACCEPT, NULL);

    if (gtk_dialog_run(GTK_DIALOG(dlg)) == GTK_RESPONSE_ACCEPT) {
        gchar *path = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(dlg));
        gchar *contents = NULL;
        gsize len = 0;
        GError *err = NULL;

        if (g_file_get_contents(path, &contents, &len, &err)) {
            if (!g_utf8_validate(contents, (gssize)len, NULL)) {
                gchar *fixed = g_utf8_make_valid(contents, (gssize)len);
                g_free(contents);
                contents = fixed;
            }
            gtk_text_buffer_set_text(e->buffer, contents, -1);
            g_free(contents);

            GtkTextIter start;
            gtk_text_buffer_get_start_iter(e->buffer, &start);
            gtk_text_buffer_place_cursor(e->buffer, &start);

            g_free(e->filename);
            e->filename = g_strdup(path);
            e->modified = FALSE;
            update_title(e);
            update_status(e);
        } else {
            show_error(e, "Could not open the file.", err->message);
            g_error_free(err);
        }
        g_free(path);
    }
    gtk_widget_destroy(dlg);
}

/* ------------------------------------------------------------------ */
/*  Callbacks                                                          */
/* ------------------------------------------------------------------ */

static void cb_new(GtkWidget *w, Editor *e)     { (void)w; do_new(e); }
static void cb_open(GtkWidget *w, Editor *e)    { (void)w; do_open(e); }
static void cb_save(GtkWidget *w, Editor *e)    { (void)w; do_save(e); }
static void cb_save_as(GtkWidget *w, Editor *e) { (void)w; do_save_as(e); }

static void cb_cut(GtkWidget *w, Editor *e)
{
    (void)w;
    gtk_text_buffer_cut_clipboard(e->buffer,
        gtk_clipboard_get(GDK_SELECTION_CLIPBOARD), TRUE);
}
static void cb_copy(GtkWidget *w, Editor *e)
{
    (void)w;
    gtk_text_buffer_copy_clipboard(e->buffer,
        gtk_clipboard_get(GDK_SELECTION_CLIPBOARD));
}
static void cb_paste(GtkWidget *w, Editor *e)
{
    (void)w;
    gtk_text_buffer_paste_clipboard(e->buffer,
        gtk_clipboard_get(GDK_SELECTION_CLIPBOARD), NULL, TRUE);
}

static void cb_wrap(GtkToggleButton *b, Editor *e)
{
    gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(e->textview),
        gtk_toggle_button_get_active(b) ? GTK_WRAP_WORD_CHAR : GTK_WRAP_NONE);
}

static gboolean cb_delete_event(GtkWidget *w, GdkEvent *ev, Editor *e)
{
    (void)w; (void)ev;
    return !confirm_discard(e);   /* TRUE = stop the close */
}

static void cb_destroy(GtkWidget *w, Editor *e)
{
    (void)w; (void)e;
    gtk_main_quit();
}

static void cb_quit(GtkWidget *w, Editor *e)
{
    (void)w;
    if (confirm_discard(e))
        gtk_widget_destroy(e->window);
}

/* ------------------------------------------------------------------ */
/*  UI construction                                                    */
/* ------------------------------------------------------------------ */

static GtkWidget *aero_button(const char *icon, const char *label,
                              gboolean green, GCallback cb, Editor *e)
{
    GtkWidget *btn = gtk_button_new();
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 5);
    gtk_box_pack_start(GTK_BOX(box),
        gtk_image_new_from_icon_name(icon, GTK_ICON_SIZE_SMALL_TOOLBAR), FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), gtk_label_new(label), FALSE, FALSE, 0);
    gtk_container_add(GTK_CONTAINER(btn), box);

    GtkStyleContext *sc = gtk_widget_get_style_context(btn);
    gtk_style_context_add_class(sc, "aqua");
    if (green) gtk_style_context_add_class(sc, "green");

    if (cb) g_signal_connect(btn, "clicked", cb, e);
    gtk_widget_set_can_focus(btn, FALSE);
    return btn;
}

static void add_accel(GtkAccelGroup *g, guint key, GdkModifierType mod,
                      GCallback cb, Editor *e)
{
    GClosure *c = g_cclosure_new_swap(cb, e, NULL);
    /* callbacks take (GtkWidget*, Editor*); swap lets us pass a NULL widget safely */
    gtk_accel_group_connect(g, key, mod, GTK_ACCEL_VISIBLE, c);
}

static gboolean accel_new(Editor *e)     { do_new(e); return TRUE; }
static gboolean accel_open(Editor *e)    { do_open(e); return TRUE; }
static gboolean accel_save(Editor *e)    { do_save(e); return TRUE; }
static gboolean accel_save_as(Editor *e) { do_save_as(e); return TRUE; }
static gboolean accel_quit(Editor *e)    { cb_quit(NULL, e); return TRUE; }

static GtkWidget *glass_box(GtkOrientation o, int spacing)
{
    GtkWidget *b = gtk_box_new(o, spacing);
    gtk_style_context_add_class(gtk_widget_get_style_context(b), "glass");
    return b;
}

static void build_ui(Editor *e)
{
    e->window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_default_size(GTK_WINDOW(e->window), 860, 600);
    gtk_style_context_add_class(gtk_widget_get_style_context(e->window), "aero");
    g_signal_connect(e->window, "delete-event", G_CALLBACK(cb_delete_event), e);
    g_signal_connect(e->window, "destroy", G_CALLBACK(cb_destroy), e);

    /* Keyboard shortcuts */
    GtkAccelGroup *ag = gtk_accel_group_new();
    gtk_window_add_accel_group(GTK_WINDOW(e->window), ag);
    add_accel(ag, GDK_KEY_n, GDK_CONTROL_MASK, G_CALLBACK(accel_new), e);
    add_accel(ag, GDK_KEY_o, GDK_CONTROL_MASK, G_CALLBACK(accel_open), e);
    add_accel(ag, GDK_KEY_s, GDK_CONTROL_MASK, G_CALLBACK(accel_save), e);
    add_accel(ag, GDK_KEY_s, GDK_CONTROL_MASK | GDK_SHIFT_MASK, G_CALLBACK(accel_save_as), e);
    add_accel(ag, GDK_KEY_q, GDK_CONTROL_MASK, G_CALLBACK(accel_quit), e);

    GtkWidget *root = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_container_set_border_width(GTK_CONTAINER(root), 12);
    gtk_container_add(GTK_CONTAINER(e->window), root);

    /* Title */
    e->title_label = gtk_label_new("Untitled - AeroPad");
    gtk_style_context_add_class(gtk_widget_get_style_context(e->title_label), "aero-title");
    gtk_widget_set_halign(e->title_label, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(root), e->title_label, FALSE, FALSE, 0);

    /* Glass toolbar */
    GtkWidget *tb = glass_box(GTK_ORIENTATION_HORIZONTAL, 6);
    gtk_box_pack_start(GTK_BOX(tb), aero_button("document-new",     "New",     FALSE, G_CALLBACK(cb_new),     e), FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(tb), aero_button("document-open",    "Open",    FALSE, G_CALLBACK(cb_open),    e), FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(tb), aero_button("document-save",    "Save",    TRUE,  G_CALLBACK(cb_save),    e), FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(tb), aero_button("document-save-as", "Save As", FALSE, G_CALLBACK(cb_save_as), e), FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(tb), gtk_separator_new(GTK_ORIENTATION_VERTICAL), FALSE, FALSE, 4);
    gtk_box_pack_start(GTK_BOX(tb), aero_button("edit-cut",   "Cut",   FALSE, G_CALLBACK(cb_cut),   e), FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(tb), aero_button("edit-copy",  "Copy",  FALSE, G_CALLBACK(cb_copy),  e), FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(tb), aero_button("edit-paste", "Paste", FALSE, G_CALLBACK(cb_paste), e), FALSE, FALSE, 0);

    GtkWidget *wrap = gtk_toggle_button_new_with_label("Word Wrap");
    gtk_style_context_add_class(gtk_widget_get_style_context(wrap), "aqua");
    gtk_widget_set_can_focus(wrap, FALSE);
    g_signal_connect(wrap, "toggled", G_CALLBACK(cb_wrap), e);
    gtk_box_pack_end(GTK_BOX(tb), wrap, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(root), tb, FALSE, FALSE, 0);

    /* Editing surface inside a frosted frame */
    GtkWidget *frame = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_style_context_add_class(gtk_widget_get_style_context(frame), "paper-frame");

    GtkWidget *scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_style_context_add_class(gtk_widget_get_style_context(scroll), "paper");
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scroll),
                                   GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);

    e->textview = gtk_text_view_new();
    gtk_style_context_add_class(gtk_widget_get_style_context(e->textview), "aero-text");
    gtk_text_view_set_left_margin(GTK_TEXT_VIEW(e->textview), 12);
    gtk_text_view_set_right_margin(GTK_TEXT_VIEW(e->textview), 12);
    gtk_text_view_set_top_margin(GTK_TEXT_VIEW(e->textview), 10);
    gtk_text_view_set_bottom_margin(GTK_TEXT_VIEW(e->textview), 10);
    e->buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(e->textview));

    gtk_container_add(GTK_CONTAINER(scroll), e->textview);
    gtk_box_pack_start(GTK_BOX(frame), scroll, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(root), frame, TRUE, TRUE, 0);

    /* Glass status bar */
    GtkWidget *sb = glass_box(GTK_ORIENTATION_HORIZONTAL, 12);
    e->info_label = gtk_label_new("");
    e->pos_label  = gtk_label_new("");
    gtk_style_context_add_class(gtk_widget_get_style_context(e->info_label), "status-text");
    gtk_style_context_add_class(gtk_widget_get_style_context(e->pos_label),  "status-text");
    gtk_box_pack_start(GTK_BOX(sb), e->info_label, FALSE, FALSE, 4);
    gtk_box_pack_end(GTK_BOX(sb), e->pos_label, FALSE, FALSE, 4);
    gtk_box_pack_start(GTK_BOX(root), sb, FALSE, FALSE, 0);

    g_signal_connect(e->buffer, "changed", G_CALLBACK(on_buffer_changed), e);
    g_signal_connect(e->buffer, "mark-set", G_CALLBACK(on_mark_set), e);
}

int main(int argc, char **argv)
{
    gtk_init(&argc, &argv);
    apply_css();

    Editor *e = g_new0(Editor, 1);
    build_ui(e);
    update_title(e);
    update_status(e);

    /* Optional: open a file passed on the command line */
    if (argc > 1) {
        gchar *contents = NULL;
        gsize len = 0;
        if (g_file_get_contents(argv[1], &contents, &len, NULL)) {
            if (!g_utf8_validate(contents, (gssize)len, NULL)) {
                gchar *fixed = g_utf8_make_valid(contents, (gssize)len);
                g_free(contents);
                contents = fixed;
            }
            gtk_text_buffer_set_text(e->buffer, contents, -1);
            g_free(contents);
            e->filename = g_strdup(argv[1]);
            e->modified = FALSE;
            update_title(e);
            update_status(e);
        }
    }

    gtk_widget_show_all(e->window);
    gtk_main();

    g_free(e->filename);
    g_free(e);
    return 0;
}
