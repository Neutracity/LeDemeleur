#include <cairo.h>
#include <gtk/gtk.h>
#include <locale.h>
#include <math.h>
#include <stdlib.h>

// --- INCLUDES PROJET ---
#include "../lr/letter_recognition.h"
#include "../lr/matrix.h"
#include "../lr/network.h"
#include "../preprocessing/preprocessing.h" // Assurez-vous d'avoir créé ce .h
#include "../rcg/rcg.h" // <--- AJOUT : Inclusion du header RCG
#include "../solver/solver.h"

// --- GLOBALS ---

// Onglet Reconnaissance
static GtkWidget *g_image_display = NULL;
static GdkPixbuf *g_current_pixbuf = NULL;
static GtkWidget *g_grid_container = NULL;
static GtkWidget *g_text_words = NULL;
static GtkWidget *g_stack = NULL;

// Boutons étape Reconnaissance
static GtkWidget *g_btn_load = NULL;
static GtkWidget *g_btn_reset = NULL;
static GtkWidget *g_btn_preproc = NULL;
static GtkWidget *g_btn_grid_reco = NULL;
static GtkWidget *g_btn_ocr = NULL;
static GtkWidget *g_btn_solve = NULL;
static GtkWidget *g_btn_export = NULL;

// Onglet Entrainement
static GtkWidget *g_text_logs = NULL;
static GtkWidget *g_file_chooser_net = NULL;
static GtkWidget *g_file_chooser_data = NULL;
static GtkWidget *g_btn_start_train = NULL;
static GtkWidget *g_spin_epochs = NULL;

// Onglet Canva & OCR
static cairo_surface_t *g_drawing_surface = NULL;
static Network *g_ocr_network = NULL;
static GtkWidget *g_lbl_ocr_result = NULL;

typedef struct {
  char *net_path;
  char *data_path;
  int epochs;
} TrainingArgs;

// --- STYLE & CSS (MATERIAL DESIGN 3 THEME) ---

static void add_style_class(GtkWidget *widget, const char *class_name) {
  GtkStyleContext *context = gtk_widget_get_style_context(widget);
  gtk_style_context_add_class(context, class_name);
}

static void load_css() {
  GtkCssProvider *provider = gtk_css_provider_new();

  const char *css_data =
      // --- BASE ---
      "window { background-color: #fffbff; color: #1c1b1f; font-family: Sans; }"

      // --- SIDEBAR ---
      "stacksidebar { background-color: #f3edf7; border-right: none; }"
      "stacksidebar list { background-color: transparent; }"
      "stacksidebar row { padding: 15px; border-radius: 0 25px 25px 0; "
      "margin-right: 10px; color: #49454f; }"
      "stacksidebar row:selected { background-color: #e8def8; color: #1d192b; "
      "font-weight: bold; }"

      // --- BOUTONS STANDARDS (Fond blanc, texte violet foncé) ---
      "button { "
      "   background-color: #fff; color: #4f378b; " /* Texte plus foncé pour
                                                       lisibilité */
      "   border: 1px solid #cac4d0; border-radius: 20px; "
      "   padding: 8px 16px; font-weight: 600; "
      "   box-shadow: none; "
      "   transition: all 0.2s; "
      "}"
      "button:hover { "
      "   background-color: #f3edf7; "
      "   box-shadow: 0 2px 4px rgba(0,0,0,0.15); "
      "   border-color: #6750a4; "
      "}"
      "button:active { background-color: #e8def8; }"
      "button:disabled { background-color: #f4f4f4; color: #999; border-color: "
      "#e0e0e0; }"

      // --- BOUTON PRIMAIRE (Fond violet, TEXTE BLANC) ---
      ".btn-primary { "
      "   background-color: #6750a4; color: #6750a4; " /* BLANC PUR */
      "   border: none; font-weight: bold; "
      "}"
      ".btn-primary:hover { "
      "   background-color: #7c62be; color: #ffffff; " /* Reste blanc au survol
                                                        */
      "   box-shadow: 0 4px 8px rgba(103, 80, 164, 0.4); "
      "}"

      // --- BOUTON DESTRUCTIVE (RESET) - Fond Rouge, Texte Blanc ---
      ".destructive-action { "
      "   background-color: #B3261E; color: #ffffff; " /* Rouge Matérial & Texte
                                                          Blanc */
      "   border: none; font-weight: bold; "
      "}"
      ".destructive-action:hover { "
      "   background-color: #dc362e; color: #ffffff; "
      "   box-shadow: 0 2px 4px rgba(179, 38, 30, 0.4); "
      "}"

      // --- CARTES ---
      ".card { "
      "   background-color: #ffffff; "
      "   border-radius: 16px; "
      "   box-shadow: 0 1px 3px rgba(0,0,0,0.12), 0 1px 2px rgba(0,0,0,0.24); "
      "   padding: 10px; margin: 5px; "
      "}"

      // --- TYPO & GRILLE ---
      "label.title { font-size: 32px; font-weight: 800; color: #1c1b1f; "
      "margin-bottom: 10px; }"
      "label.slogan { font-size: 16px; color: #49454f; font-style: italic; "
      "margin-bottom: 30px; }"
      "label.section-title { font-size: 18px; font-weight: 600; color: "
      "#6750a4; margin-bottom: 5px; }"
      "label.big-letter { font-size: 200px; font-weight: bold; color: #6750a4; "
      "}"
      "label.dim-label { color: #777; font-size: 12px; }"

      "entry.grid-cell { "
      "   background-color: #f7f2fa; border: none; border-radius: 4px; "
      "   font-family: Monospace; font-weight: bold; font-size: 16px; color: "
      "#1c1b1f; "
      "   min-height: 30px; min-width: 30px; "
      "}"
      "entry.grid-cell:focus { background-color: #e8def8; color: #1d192b; }"
    "entry.highlighted { "
      "   background-color: #4caf50; " /* Vert Material Design */
      "   color: #ffffff; "            /* Texte en blanc pour le contraste */
      "   font-weight: bold; "
      "   transition: background-color 0.3s ease; " /* Petit effet d'animation */
      "}";

  gtk_css_provider_load_from_data(provider, css_data, -1, NULL);
  gtk_style_context_add_provider_for_screen(
      gdk_screen_get_default(), GTK_STYLE_PROVIDER(provider),
      GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
  g_object_unref(provider);
}

static void log_to_terminal(const char *message) {
  if (!g_text_logs)
    return;
  GtkTextBuffer *buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(g_text_logs));
  GtkTextIter end;
  gtk_text_buffer_get_end_iter(buffer, &end);
  gtk_text_buffer_insert(buffer, &end, message, -1);
  gtk_text_buffer_insert(buffer, &end, "\n", -1);
}

// --- CALLBACKS & LOGIQUE ---

static gboolean on_draw_image_event(GtkWidget *widget, cairo_t *cr,
                                    gpointer user_data) {
  if (g_current_pixbuf == NULL)
    return FALSE;
  guint width = gtk_widget_get_allocated_width(widget);
  guint height = gtk_widget_get_allocated_height(widget);
  int img_w = gdk_pixbuf_get_width(g_current_pixbuf);
  int img_h = gdk_pixbuf_get_height(g_current_pixbuf);
  double scale = (double)width / img_w < (double)height / img_h
                     ? (double)width / img_w
                     : (double)height / img_h;

  cairo_translate(cr, (width - img_w * scale) / 2.0,
                  (height - img_h * scale) / 2.0);
  cairo_scale(cr, scale, scale);
  gdk_cairo_set_source_pixbuf(cr, g_current_pixbuf, 0, 0);
  cairo_paint(cr);
  return FALSE;
}

static void update_buttons_state(int step) {
  gtk_widget_set_sensitive(g_btn_preproc, step >= 1);
  gtk_widget_set_sensitive(g_btn_grid_reco, step >= 2);
  gtk_widget_set_sensitive(g_btn_ocr, step >= 3);
  gtk_widget_set_sensitive(g_btn_solve, step >= 4);

  if (g_btn_export) {
      gtk_widget_set_sensitive(g_btn_export, step >= 4); 
  }

  // Petit effet visuel : le bouton actif suivant devient "Primaire" (couleur
  // pleine)
  if (step == 1)
    add_style_class(g_btn_preproc, "btn-primary");
  else
    gtk_style_context_remove_class(gtk_widget_get_style_context(g_btn_preproc),
                                   "btn-primary");

  if (step == 2)
    add_style_class(g_btn_grid_reco, "btn-primary");
  else
    gtk_style_context_remove_class(
        gtk_widget_get_style_context(g_btn_grid_reco), "btn-primary");
}

static void on_reset_clicked(GtkWidget *widget, gpointer user_data) {
    // 1. Nettoyage de l'interface GTK (Inchangé)
    if (g_current_pixbuf) g_clear_object(&g_current_pixbuf);
    
    GList *children = gtk_container_get_children(GTK_CONTAINER(g_grid_container));
    for (GList *iter = children; iter != NULL; iter = g_list_next(iter)) {
        gtk_widget_destroy(GTK_WIDGET(iter->data));
    }
    g_list_free(children);

    if (g_text_words) {
        GtkTextBuffer *buf = gtk_text_view_get_buffer(GTK_TEXT_VIEW(g_text_words));
        gtk_text_buffer_set_text(buf, "", -1);
    }

    // 2. SUPPRESSION DES FICHIERS (Version "One-Liner")
    // On supprime tous les fichiers texte, images de debug et temporaires d'un coup
    system("rm -f coordinates.txt grid.txt words.txt debug_grid.png temp_*.png result.png");

    // 3. SUPPRESSION DU DOSSIER LETTERS
    // 'rm -rf' force la suppression récursive sans poser de questions
    system("rm -f letters/*");

    // Rafraichissement UI
    gtk_widget_queue_draw(g_image_display);
    update_buttons_state(0);
    g_print("Reset complet effectué (via system rm).\n");
}

static void on_load_image_response(GtkDialog *dialog, gint response_id,
                                   gpointer user_data) {
  if (response_id == GTK_RESPONSE_ACCEPT) {
    GtkFileChooser *chooser = GTK_FILE_CHOOSER(dialog);
    gchar *filename = gtk_file_chooser_get_filename(chooser);
    if (filename) {
      if (g_current_pixbuf)
        g_clear_object(&g_current_pixbuf);
      g_current_pixbuf = gdk_pixbuf_new_from_file(filename, NULL);
      if (g_current_pixbuf) {
        gtk_widget_queue_draw(g_image_display);
        update_buttons_state(1);
      }
      g_free(filename);
    }
  }
  gtk_widget_destroy(GTK_WIDGET(dialog));
}

static void on_export_clicked(GtkWidget *widget, gpointer user_data) {
    if (!g_current_pixbuf) {
        g_print("Erreur: Pas d'image à exporter.\n");
        return;
    }

    GtkWidget *dialog = gtk_file_chooser_dialog_new(
        "Exporter le Résultat",
        NULL, // Parent window (peut être NULL ici ou GTK_WINDOW(toplevel))
        GTK_FILE_CHOOSER_ACTION_SAVE,
        "_Annuler", GTK_RESPONSE_CANCEL,
        "_Enregistrer", GTK_RESPONSE_ACCEPT,
        NULL);

    // Nom par défaut
    gtk_file_chooser_set_current_name(GTK_FILE_CHOOSER(dialog), "resultat_solver.png");
    
    // Confirmation d'écrasement si le fichier existe
    gtk_file_chooser_set_do_overwrite_confirmation(GTK_FILE_CHOOSER(dialog), TRUE);

    if (gtk_dialog_run(GTK_DIALOG(dialog)) == GTK_RESPONSE_ACCEPT) {
        char *filename = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(dialog));
        
        // Petit trick : s'assurer que ça finit par .png
        if (!g_str_has_suffix(filename, ".png")) {
            char *new_name = g_strdup_printf("%s.png", filename);
            g_free(filename);
            filename = new_name;
        }

        GError *err = NULL;
        // On sauvegarde g_current_pixbuf (qui contient l'image finale du solver)
        if (gdk_pixbuf_save(g_current_pixbuf, filename, "png", &err, NULL)) {
            g_print("Image exportée avec succès : %s\n", filename);
         } else {
            g_print("Erreur sauvegarde : %s\n", err->message);
            g_error_free(err);
        }
        g_free(filename);
    }

    gtk_widget_destroy(dialog);
}

static GtkWidget* get_grid_child_at(GtkGrid *grid, int col, int row) {
    GList *children = gtk_container_get_children(GTK_CONTAINER(grid));
    GList *l;
    GtkWidget *target = NULL;
    
    for (l = children; l != NULL; l = l->next) {
        GtkWidget *child = l->data;
        int c, r, w, h;
        gtk_container_child_get(GTK_CONTAINER(grid), child,
                                "left-attach", &c, "top-attach", &r,
                                "width", &w, "height", &h, NULL);
        if (c == col && r == row) {
            target = child;
            break;
        }
    }
    g_list_free(children);
    return target;
}

static void on_btn_load_clicked(GtkWidget *widget, gpointer user_data) {
  GtkWidget *dialog = gtk_file_chooser_dialog_new(
      "Ouvrir Image", NULL, GTK_FILE_CHOOSER_ACTION_OPEN, "_Annuler",
      GTK_RESPONSE_CANCEL, "_Ouvrir", GTK_RESPONSE_ACCEPT, NULL);
  gtk_window_present(GTK_WINDOW(dialog));
  g_signal_connect(dialog, "response", G_CALLBACK(on_load_image_response),
                   NULL);
}

// --- LOGIQUE STEP (AVEC PREPROCESSING ET RCG) ---
// --- LOGIQUE STEP (AVEC PREPROCESSING ET RCG) ---
static void on_step_clicked(GtkWidget *widget, gpointer data) {
    const char *step = (const char *)data;

    // 1. PREPROCESSING
    if (strcmp(step, "preprocessing") == 0) {
        g_print("Action: Preprocessing...\n");
        if (g_current_pixbuf) {
            const char *temp_in = "temp_preproc_in.png";
            GError *err = NULL;
            if (gdk_pixbuf_save(g_current_pixbuf, temp_in, "png", &err, NULL)) {
                preprocess_pipeline((char *)temp_in);
                GdkPixbuf *new_pixbuf = gdk_pixbuf_new_from_file("result.png", &err);
                if (new_pixbuf) {
                    g_object_unref(g_current_pixbuf);
                    g_current_pixbuf = new_pixbuf;
                    gtk_widget_queue_draw(g_image_display);
                }
                remove(temp_in);
            }
        }
        update_buttons_state(2);
    }
    // 2. GRID DETECTION
    else if (strcmp(step, "grid_reco") == 0) {
        g_print("Action: Détection de grille (RCG)...\n");
        if (g_current_pixbuf) {
            const char *temp_grid_in = "temp_rcg_in.png";
            GError *err = NULL;
            if (gdk_pixbuf_save(g_current_pixbuf, temp_grid_in, "png", &err, NULL)) {
                rcg_pipeline((char*)temp_grid_in); // Cast explicit warning fix
                GdkPixbuf *debug_result = gdk_pixbuf_new_from_file("debug_grid.png", &err);
                if (debug_result) {
                    g_object_unref(g_current_pixbuf);
                    g_current_pixbuf = debug_result;
                    gtk_widget_queue_draw(g_image_display);
                }
                remove(temp_grid_in);
            }
        }
        update_buttons_state(3);
    }
    // 3. OCR
    else if (strcmp(step, "ocr") == 0) {
        if (!g_ocr_network) {
            g_print("Erreur: Réseau non chargé.\n");
            return;
        }

        g_print("Lancement OCR...\n");
        letter_recognition_pipeline(g_ocr_network, "grid.txt", "words.txt");

        // Chargement de la grille
        FILE *f_grid = fopen("grid.txt", "r");
        if (f_grid) {
            int rows = 0, cols = 0;
            if (fscanf(f_grid, "%d %d\n", &rows, &cols) == 2) {
                GList *children = gtk_container_get_children(GTK_CONTAINER(g_grid_container));
                for (GList *iter = children; iter != NULL; iter = g_list_next(iter))
                    gtk_widget_destroy(GTK_WIDGET(iter->data));
                g_list_free(children);

                for (int r = 0; r < rows; r++) {
                    for (int c = 0; c < cols; c++) {
                        char char_val = '?';
                        int read_c;
                        do { read_c = fgetc(f_grid); } while (read_c == '\n' || read_c == '\r');
                        if (read_c != EOF) char_val = (char)read_c;

                        GtkWidget *e = gtk_entry_new();
                        gtk_entry_set_max_length(GTK_ENTRY(e), 1);
                        gtk_entry_set_width_chars(GTK_ENTRY(e), 2);
                        gtk_entry_set_alignment(GTK_ENTRY(e), 0.5);
                        char str[2] = {char_val, '\0'};
                        gtk_entry_set_text(GTK_ENTRY(e), str);
                        add_style_class(e, "grid-cell");
                        gtk_grid_attach(GTK_GRID(g_grid_container), e, c, r, 1, 1);
                    }
                }
                gtk_widget_show_all(g_grid_container);
                g_print("Grille %dx%d chargée.\n", rows, cols);
            }
            fclose(f_grid);
        }

        // Chargement des mots
        if (g_text_words) {
            FILE *f_words = fopen("words.txt", "r");
            GtkTextBuffer *buf = gtk_text_view_get_buffer(GTK_TEXT_VIEW(g_text_words));
            if (f_words) {
                fseek(f_words, 0, SEEK_END);
                long length = ftell(f_words);
                fseek(f_words, 0, SEEK_SET);
                char *content = malloc(length + 1);
                if (content) {
                    fread(content, 1, length, f_words);
                    content[length] = '\0';
                    gtk_text_buffer_set_text(buf, content, -1);
                    free(content);
                }
                fclose(f_words);
            } else {
                gtk_text_buffer_set_text(buf, "Pas de mots détectés.", -1);
            }
        }
        update_buttons_state(4);
    } 
    // <--- ICI : L'accolade fermente de l'OCR est bien là, le Solver est DEHORS

    // 4. SOLVER
    else if (strcmp(step, "solver") == 0) {
        if (!g_current_pixbuf) return;

        g_print("Action: Sauvegarde des modifications et Résolution...\n");

        // A. Sauvegarder GRILLE
        int max_col = 0, max_row = 0;
        GList *children = gtk_container_get_children(GTK_CONTAINER(g_grid_container));
        for (GList *l = children; l != NULL; l = l->next) {
            int c, r;
            gtk_container_child_get(GTK_CONTAINER(g_grid_container), GTK_WIDGET(l->data),
                                    "left-attach", &c, "top-attach", &r, NULL);
            if (c > max_col) max_col = c;
            if (r > max_row) max_row = r;
        }
        g_list_free(children);

        int rows = max_row + 1;
        int cols = max_col + 1;

        FILE *f_grid = fopen("grid.txt", "w");
        if (f_grid) {
            fprintf(f_grid, "%d %d\n", rows, cols);
            for (int r = 0; r < rows; r++) {
                for (int c = 0; c < cols; c++) {
                    GtkWidget *entry = get_grid_child_at(GTK_GRID(g_grid_container), c, r);
                    const char *txt = "?";
                    if (entry && GTK_IS_ENTRY(entry)) {
                        txt = gtk_entry_get_text(GTK_ENTRY(entry));
                        if (strlen(txt) == 0) txt = "?";
                    }
                    fputc(txt[0], f_grid);
                }
                fputc('\n', f_grid);
            }
            fclose(f_grid);
        }

        // B. Sauvegarder MOTS
        if (g_text_words) {
            GtkTextBuffer *buf = gtk_text_view_get_buffer(GTK_TEXT_VIEW(g_text_words));
            GtkTextIter start, end;
            gtk_text_buffer_get_start_iter(buf, &start);
            gtk_text_buffer_get_end_iter(buf, &end);
            char *text = gtk_text_buffer_get_text(buf, &start, &end, FALSE);

            FILE *f_words = fopen("words.txt", "w");
            if (f_words) {
                fputs(text, f_words);
                fclose(f_words);
            }
            g_free(text);
        }

        // C. SOLVER (Dessin lignes)
        GError *err = NULL;
        GdkPixbuf *clean_bg = gdk_pixbuf_new_from_file("result.png", &err);

        if (!clean_bg) {
            g_print("Attention: result.png introuvable, utilisation de l'image actuelle.\n");
            if (err) g_error_free(err);
            clean_bg = g_current_pixbuf; 
            // Note : on ne ref pas ici car on ne veut pas unref clean_bg si c'est g_current_pixbuf
            g_object_ref(clean_bg); // On ajoute une ref pour simplifier la gestion mémoire après
        }

        // 2. On lance le solver sur cette image propre
        GdkPixbuf *solved_pixbuf = solver_pipeline_pixbuf("grid.txt", "words.txt", "coordinates.txt", clean_bg);
        
        // On libère l'image chargée temporairement (clean_bg)
        g_object_unref(clean_bg);

        // 3. Mise à jour de l'affichage global avec le résultat FINAL
        if (solved_pixbuf) {
            if (g_current_pixbuf) g_object_unref(g_current_pixbuf);
            g_current_pixbuf = solved_pixbuf; // g_current_pixbuf est maintenant l'image propre + lignes
            gtk_widget_queue_draw(g_image_display);
        }

        // D. COLORATION (Grid UI)
        struct grid *g = create_grid("grid.txt");
        char **words = create_word_list("words.txt");

        int i = 0;
        while ((words[i])[0] != 0) {
            int *wc = searchWord(g, words[i]);
            if (wc != NULL) {
                int c1 = wc[0], r1 = wc[1];
                int c2 = wc[2], r2 = wc[3];
                int dx = (c2 == c1) ? 0 : (c2 > c1 ? 1 : -1);
                int dy = (r2 == r1) ? 0 : (r2 > r1 ? 1 : -1);
                int len = (dx != 0) ? abs(c2 - c1) : abs(r2 - r1);

                int curr_c = c1;
                int curr_r = r1;
                for (int k = 0; k <= len; k++) {
                    GtkWidget *cell = get_grid_child_at(GTK_GRID(g_grid_container), curr_c, curr_r);
                    if (cell) {
                        add_style_class(cell, "highlighted");
                    }
                    curr_c += dx;
                    curr_r += dy;
                }
                free(wc);
            }
            i++;
        }
        gtk_widget_show_all(g_grid_container);

        // Nettoyage structures solver
        for(int x=0; x<g->rows; x++) free(g->grid[x]);
        free(g->grid); free(g);
        int w_idx=0; while(words[w_idx][0]!=0){ free(words[w_idx]); w_idx++; }
        free(words);

        g_print("Résolution terminée.\n");
    }
}

  // --- LOGIQUE CANVA ---

  static void clear_surface(void) {
    cairo_t *cr = cairo_create(g_drawing_surface);
    cairo_set_source_rgb(cr, 1, 1, 1);
    cairo_paint(cr);
    cairo_destroy(cr);
  }

  static gboolean on_canvas_configure(
      GtkWidget * widget, GdkEventConfigure * event, gpointer data) {
    if (g_drawing_surface)
      cairo_surface_destroy(g_drawing_surface);
    g_drawing_surface = gdk_window_create_similar_surface(
        gtk_widget_get_window(widget), CAIRO_CONTENT_COLOR,
        gtk_widget_get_allocated_width(widget),
        gtk_widget_get_allocated_height(widget));
    clear_surface();
    return TRUE;
  }

  static gboolean on_canvas_draw(GtkWidget * widget, cairo_t * cr,
                                 gpointer data) {
    cairo_set_source_surface(cr, g_drawing_surface, 0, 0);
    cairo_paint(cr);
    return FALSE;
  }

  static void draw_brush(GtkWidget * widget, gdouble x, gdouble y) {
    cairo_t *cr = cairo_create(g_drawing_surface);
    cairo_set_source_rgb(cr, 0, 0, 0); // Noir
    cairo_set_line_width(cr, 20.0);
    cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
    cairo_rectangle(cr, x - 10, y - 10, 20, 20);
    cairo_fill(cr);
    cairo_destroy(cr);
    gtk_widget_queue_draw(widget);
  }

  static gboolean on_canvas_button_press(
      GtkWidget * widget, GdkEventButton * event, gpointer data) {
    if (event->button == GDK_BUTTON_PRIMARY && g_drawing_surface)
      draw_brush(widget, event->x, event->y);
    if (event->button == GDK_BUTTON_SECONDARY && g_drawing_surface) {
      clear_surface();
      gtk_widget_queue_draw(widget);
      if (g_lbl_ocr_result)
        gtk_label_set_text(GTK_LABEL(g_lbl_ocr_result), "?");
    }
    return TRUE;
  }

  static gboolean on_canvas_motion(GtkWidget * widget, GdkEventMotion * event,
                                   gpointer data) {
    if (event->state & GDK_BUTTON1_MASK && g_drawing_surface)
      draw_brush(widget, event->x, event->y);
    return TRUE;
  }

  static void on_btn_detect_letter_clicked(GtkWidget * btn, gpointer data) {
    if (!g_ocr_network) {
      g_print("Erreur : Réseau non chargé !\n");
      return;
    }

    const char *temp_filename = "temp_drawing_input.png";
    cairo_surface_write_to_png(g_drawing_surface, temp_filename);

    Matrix *input = matrix_from_png((char *)temp_filename);
    Matrix *output = network_predict(g_ocr_network, input);
    char result = matrix_restoletter(output);

    char text_buffer[2] = {(result == '*' ? '?' : result), '\0'};
    gtk_label_set_text(GTK_LABEL(g_lbl_ocr_result), text_buffer);

    matrix_free(input);
    matrix_free(output);
    remove(temp_filename);
  }

  // --- CREATION DES PAGES (INTERFACE) ---

  static void go_to_reco(GtkWidget * widget, gpointer data) {
    gtk_stack_set_visible_child_name(GTK_STACK(g_stack), "reco");
  }

  static GtkWidget *create_page_presentation() {
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 25);
    gtk_widget_set_halign(box, GTK_ALIGN_CENTER);
    gtk_widget_set_valign(box, GTK_ALIGN_CENTER);

    // Titre
    GtkWidget *title = gtk_label_new("Le Démêleur");
    add_style_class(title, "title");
    gtk_box_pack_start(GTK_BOX(box), title, FALSE, FALSE, 0);

    // Logo
    GError *err = NULL;
    GdkPixbuf *original_pb = gdk_pixbuf_new_from_file("logo.png", &err);
    GtkWidget *logo_widget;
    if (original_pb) {
      int w = gdk_pixbuf_get_width(original_pb);
      int h = gdk_pixbuf_get_height(original_pb);
      int target_w = 400;
      int target_h = (target_w * h) / w;
      GdkPixbuf *scaled_pb = gdk_pixbuf_scale_simple(
          original_pb, target_w, target_h, GDK_INTERP_BILINEAR);
      logo_widget = gtk_image_new_from_pixbuf(scaled_pb);
      g_object_unref(original_pb);
      g_object_unref(scaled_pb);
    } else {
      logo_widget =
          gtk_image_new_from_icon_name("image-missing", GTK_ICON_SIZE_DIALOG);
      gtk_image_set_pixel_size(GTK_IMAGE(logo_widget), 200);
      if (err)
        g_error_free(err);
    }
    gtk_box_pack_start(GTK_BOX(box), logo_widget, FALSE, FALSE, 0);

    // Slogan
    GtkWidget *slogan =
        gtk_label_new("Bonjour moussaillon, prêt à démêler ton problème ?");
    add_style_class(slogan, "slogan");
    gtk_box_pack_start(GTK_BOX(box), slogan, FALSE, FALSE, 0);

    // Bouton Start (Style Primaire)
    GtkWidget *btn_go = gtk_button_new_with_label("Commencer l'Analyse");
    add_style_class(btn_go, "btn-primary"); // Classe spéciale MD3
    g_signal_connect(btn_go, "clicked", G_CALLBACK(go_to_reco), NULL);
    gtk_widget_set_halign(btn_go, GTK_ALIGN_CENTER);

    // On met le bouton dans un petit container pour l'agrandir un peu
    gtk_widget_set_size_request(btn_go, 200, 50);
    gtk_box_pack_start(GTK_BOX(box), btn_go, FALSE, FALSE, 0);

    return box;
  }

  static GtkWidget* create_page_recognition() {
    GtkWidget *vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 15);
    gtk_container_set_border_width(GTK_CONTAINER(vbox), 20);

    // --- ZONE CONTENU ---
    GtkWidget *hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 20);
    gtk_box_pack_start(GTK_BOX(vbox), hbox, TRUE, TRUE, 0);

    // 1. CARTE GAUCHE : IMAGE SOURCE
    GtkWidget *card_img = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    add_style_class(card_img, "card");
    gtk_box_pack_start(GTK_BOX(hbox), card_img, TRUE, TRUE, 0);
    
    GtkWidget *lbl_img = gtk_label_new("Image Source");
    add_style_class(lbl_img, "section-title");
    gtk_box_pack_start(GTK_BOX(card_img), lbl_img, FALSE, FALSE, 10);

    g_image_display = gtk_drawing_area_new();
    gtk_box_pack_start(GTK_BOX(card_img), g_image_display, TRUE, TRUE, 0);
    g_signal_connect(g_image_display, "draw", G_CALLBACK(on_draw_image_event), NULL);

    // 2. CARTE DROITE : GRILLE ET MOTS (Split)
    GtkWidget *card_right = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    add_style_class(card_right, "card");
    gtk_box_pack_start(GTK_BOX(hbox), card_right, TRUE, TRUE, 0);

    // Division verticale : Grille en haut, Mots en bas
    GtkWidget *vpaned = gtk_paned_new(GTK_ORIENTATION_VERTICAL);
    gtk_box_pack_start(GTK_BOX(card_right), vpaned, TRUE, TRUE, 0);

    // -- HAUT : GRILLE --
    GtkWidget *box_grid = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
    GtkWidget *lbl_grid = gtk_label_new("Grille Détectée");
    add_style_class(lbl_grid, "section-title");
    gtk_box_pack_start(GTK_BOX(box_grid), lbl_grid, FALSE, FALSE, 5);

    GtkWidget *scr_grid = gtk_scrolled_window_new(NULL, NULL);
    gtk_box_pack_start(GTK_BOX(box_grid), scr_grid, TRUE, TRUE, 0);
    
    g_grid_container = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(g_grid_container), 2);
    gtk_grid_set_column_spacing(GTK_GRID(g_grid_container), 2);
    gtk_widget_set_halign(g_grid_container, GTK_ALIGN_CENTER);
    gtk_widget_set_valign(g_grid_container, GTK_ALIGN_CENTER);
    gtk_container_add(GTK_CONTAINER(scr_grid), g_grid_container);
    
    gtk_paned_pack1(GTK_PANED(vpaned), box_grid, TRUE, FALSE); // Resize = TRUE, Shrink = FALSE

    // -- BAS : LISTE DE MOTS --
    GtkWidget *box_words = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
    // Petit séparateur ou marge
    gtk_widget_set_margin_top(box_words, 10);

    GtkWidget *lbl_words = gtk_label_new("Liste de Mots ");
    add_style_class(lbl_words, "section-title");
    gtk_widget_set_halign(lbl_words, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(box_words), lbl_words, FALSE, FALSE, 5);

    GtkWidget *scr_words = gtk_scrolled_window_new(NULL, NULL);
    gtk_box_pack_start(GTK_BOX(box_words), scr_words, TRUE, TRUE, 0);

    g_text_words = gtk_text_view_new();
    gtk_text_view_set_monospace(GTK_TEXT_VIEW(g_text_words), TRUE);
    // Le texte est modifiable par défaut dans un GtkTextView
    gtk_container_add(GTK_CONTAINER(scr_words), g_text_words);

    gtk_paned_pack2(GTK_PANED(vpaned), box_words, FALSE, FALSE); // Resize = FALSE (Taille fixe/minimale)
    
    // Position du séparateur (environ 2/3 pour la grille)
    gtk_paned_set_position(GTK_PANED(vpaned), 400); 

    // --- BARRE D'OUTILS ---
    GtkWidget *tools_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10); 
    gtk_widget_set_halign(tools_box, GTK_ALIGN_CENTER);
    
    GtkWidget *card_tools = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    add_style_class(card_tools, "card");
    gtk_container_add(GTK_CONTAINER(card_tools), tools_box);
    gtk_box_pack_start(GTK_BOX(vbox), card_tools, FALSE, FALSE, 0);

    g_btn_load = gtk_button_new_with_label("1. Charger");
    add_style_class(g_btn_load, "btn-primary");
    g_btn_preproc = gtk_button_new_with_label("2. Preproc");
    g_btn_grid_reco = gtk_button_new_with_label("3. Grille");
    g_btn_ocr = gtk_button_new_with_label("4. OCR");
    g_btn_solve = gtk_button_new_with_label("5. Solver");
    g_btn_export = gtk_button_new_from_icon_name("document-save", GTK_ICON_SIZE_BUTTON);
    gtk_widget_set_tooltip_text(g_btn_export, "Exporter le résultat (.png)");
    g_btn_reset = gtk_button_new_with_label("Recommencer");
    add_style_class(g_btn_reset, "destructive-action");

    gtk_box_pack_start(GTK_BOX(tools_box), g_btn_load, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(tools_box), g_btn_preproc, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(tools_box), g_btn_grid_reco, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(tools_box), g_btn_ocr, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(tools_box), g_btn_solve, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(tools_box), gtk_separator_new(GTK_ORIENTATION_VERTICAL), FALSE, FALSE, 10);
    gtk_box_pack_start(GTK_BOX(tools_box), g_btn_reset, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(tools_box), g_btn_export, FALSE, FALSE, 5);

    g_signal_connect(g_btn_load, "clicked", G_CALLBACK(on_btn_load_clicked), NULL);
    g_signal_connect(g_btn_preproc, "clicked", G_CALLBACK(on_step_clicked), "preprocessing");
    g_signal_connect(g_btn_grid_reco, "clicked", G_CALLBACK(on_step_clicked), "grid_reco");
    g_signal_connect(g_btn_ocr, "clicked", G_CALLBACK(on_step_clicked), "ocr");
    g_signal_connect(g_btn_solve, "clicked", G_CALLBACK(on_step_clicked), "solver");
    g_signal_connect(g_btn_reset, "clicked", G_CALLBACK(on_reset_clicked), NULL);
    g_signal_connect(g_btn_export, "clicked", G_CALLBACK(on_export_clicked), NULL);

    update_buttons_state(0);
    return vbox;
}

  // Cette fonction est appelée par le thread principal pour mettre à jour l'UI
  static gboolean update_log_ui(gpointer user_data) {
    char *msg = (char *)user_data;
    if (g_text_logs) {
      GtkTextBuffer *buffer =
          gtk_text_view_get_buffer(GTK_TEXT_VIEW(g_text_logs));
      GtkTextIter end;
      gtk_text_buffer_get_end_iter(buffer, &end);
      gtk_text_buffer_insert(buffer, &end, msg, -1);
      gtk_text_buffer_insert(buffer, &end, "\n", -1);

      // Auto-scroll en bas
      GtkTextMark *mark =
          gtk_text_buffer_create_mark(buffer, NULL, &end, FALSE);
      gtk_text_view_scroll_to_mark(GTK_TEXT_VIEW(g_text_logs), mark, 0.0, TRUE,
                                   0.0, 1.0);
      gtk_text_buffer_delete_mark(buffer, mark);
    }
    g_free(msg);  // On libère la chaine dupliquée
    return FALSE; // On ne répète pas l'action
  }

  // Cette fonction est appelée par le thread d'entrainement (network.c)
  static void on_train_log(const char *message) {
    // On doit dupliquer le message car il vient d'un autre thread
    char *msg_copy = g_strdup(message);
    // On demande à GTK d'exécuter update_log_ui sur le thread principal
    gdk_threads_add_idle(update_log_ui, msg_copy);
  }

  static gboolean on_training_finished(gpointer data) {
    gtk_widget_set_sensitive(g_btn_start_train, TRUE);
    on_train_log("--- Fin du processus ---");
    return FALSE;
  }

  // --- THREAD D'ENTRAINEMENT ---

  static void *training_worker(void *data) {
    TrainingArgs *args = (TrainingArgs *)data;

    // Appel de la nouvelle fonction dans network.c
    // Rate est fixé à 0.1 pour l'exemple, mais pourrait être paramétrable
    network_train_and_save(args->net_path, args->data_path, args->epochs, 0.1,
                           on_train_log);

    free(args->net_path);
    free(args->data_path);
    free(args);

    // Réactiver le bouton via le main thread
    gdk_threads_add_idle(on_training_finished, NULL);
    return NULL;
  }

  static void on_btn_start_train_clicked(GtkWidget * widget, gpointer data) {
    // 1. Récupération des chemins
    char *net_path =
        gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(g_file_chooser_net));
    char *data_path =
        gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(g_file_chooser_data));
    int epochs =
        gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(g_spin_epochs));

    if (!net_path || !data_path) {
      on_train_log("Erreur : Veuillez sélectionner un fichier réseau et un "
                   "dossier de données.");
      return;
    }

    // 2. Désactiver le bouton pour éviter double-click
    gtk_widget_set_sensitive(g_btn_start_train, FALSE);

    // Vider les logs
    GtkTextBuffer *buf = gtk_text_view_get_buffer(GTK_TEXT_VIEW(g_text_logs));
    gtk_text_buffer_set_text(buf, "", -1);

    // 3. Préparation des arguments
    TrainingArgs *args = malloc(sizeof(TrainingArgs));
    args->net_path = net_path;   // Le thread devra free ceci
    args->data_path = data_path; // Le thread devra free ceci
    args->epochs = epochs;

    // 4. Lancement du thread
    pthread_t tid;
    pthread_create(&tid, NULL, training_worker, args);
    pthread_detach(tid); // On laisse le thread vivre sa vie
  }

  static GtkWidget *create_page_training() {
    GtkWidget *vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 15);
    gtk_container_set_border_width(GTK_CONTAINER(vbox), 20);

    // --- Carte Configuration ---
    GtkWidget *card_config = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    add_style_class(card_config, "card");
    gtk_box_pack_start(GTK_BOX(vbox), card_config, FALSE, FALSE, 0);

    GtkWidget *lbl_title = gtk_label_new("Configuration de l'Entraînement");
    add_style_class(lbl_title, "section-title");
    gtk_box_pack_start(GTK_BOX(card_config), lbl_title, FALSE, FALSE, 5);

    // Grille pour aligner labels et inputs
    GtkWidget *grid = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(grid), 10);
    gtk_grid_set_column_spacing(GTK_GRID(grid), 10);
    gtk_box_pack_start(GTK_BOX(card_config), grid, FALSE, FALSE, 0);

    // 1. Fichier Réseau (.net)
    GtkWidget *lbl_net = gtk_label_new("Fichier Réseau (.net) :");
    gtk_widget_set_halign(lbl_net, GTK_ALIGN_END);

    // CORRECTION ICI : Utilisation de ACTION_OPEN au lieu de SAVE
    g_file_chooser_net = gtk_file_chooser_button_new(
        "Choisir un réseau", GTK_FILE_CHOOSER_ACTION_OPEN);

    // Ajout d'un filtre pour ne voir que les fichiers .net
    GtkFileFilter *filter = gtk_file_filter_new();
    gtk_file_filter_set_name(filter, "Fichiers Réseau (*.net)");
    gtk_file_filter_add_pattern(filter, "*.net");
    gtk_file_chooser_add_filter(GTK_FILE_CHOOSER(g_file_chooser_net), filter);

    // On sélectionne ocr.net par défaut s'il existe
    gtk_file_chooser_set_filename(GTK_FILE_CHOOSER(g_file_chooser_net),
                                  "ocr.net");

    gtk_grid_attach(GTK_GRID(grid), lbl_net, 0, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), g_file_chooser_net, 1, 0, 1, 1);

    // 2. Dossier Dataset
    GtkWidget *lbl_data = gtk_label_new("Dossier Dataset :");
    gtk_widget_set_halign(lbl_data, GTK_ALIGN_END);
    g_file_chooser_data = gtk_file_chooser_button_new(
        "Sélectionner dossier", GTK_FILE_CHOOSER_ACTION_SELECT_FOLDER);
    // Défaut
    gtk_file_chooser_set_current_folder(GTK_FILE_CHOOSER(g_file_chooser_data),
                                        "./dataset");

    gtk_grid_attach(GTK_GRID(grid), lbl_data, 0, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), g_file_chooser_data, 1, 1, 1, 1);

    // 3. Epochs
    GtkWidget *lbl_epochs = gtk_label_new("Nombre d'Epochs :");
    gtk_widget_set_halign(lbl_epochs, GTK_ALIGN_END);
    g_spin_epochs = gtk_spin_button_new_with_range(1, 10000, 1);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(g_spin_epochs),
                              100); // Valeur défaut

    gtk_grid_attach(GTK_GRID(grid), lbl_epochs, 0, 2, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), g_spin_epochs, 1, 2, 1, 1);

    // Bouton START
    g_btn_start_train = gtk_button_new_with_label("Lancer l'Entraînement");
    add_style_class(g_btn_start_train, "btn-primary");
    g_signal_connect(g_btn_start_train, "clicked",
                     G_CALLBACK(on_btn_start_train_clicked), NULL);
    gtk_widget_set_margin_top(g_btn_start_train, 10);
    gtk_box_pack_start(GTK_BOX(card_config), g_btn_start_train, FALSE, FALSE,
                       0);

    // --- Carte Logs ---
    GtkWidget *card_logs = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    add_style_class(card_logs, "card");
    gtk_box_pack_start(GTK_BOX(vbox), card_logs, TRUE, TRUE, 0);

    GtkWidget *lbl_logs = gtk_label_new("Sortie Terminal");
    add_style_class(lbl_logs, "section-title");
    gtk_box_pack_start(GTK_BOX(card_logs), lbl_logs, FALSE, FALSE, 0);

    GtkWidget *scr = gtk_scrolled_window_new(NULL, NULL);
    gtk_box_pack_start(GTK_BOX(card_logs), scr, TRUE, TRUE, 0);

    g_text_logs = gtk_text_view_new();
    gtk_text_view_set_editable(GTK_TEXT_VIEW(g_text_logs), FALSE);
    gtk_text_view_set_monospace(GTK_TEXT_VIEW(g_text_logs), TRUE);
    gtk_text_view_set_left_margin(GTK_TEXT_VIEW(g_text_logs), 10);
    gtk_container_add(GTK_CONTAINER(scr), g_text_logs);

    return vbox;
  }

  static GtkWidget *create_page_canvas() {
    GtkWidget *vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 20);
    gtk_container_set_border_width(GTK_CONTAINER(vbox), 30);
    gtk_widget_set_halign(vbox, GTK_ALIGN_CENTER);

    GtkWidget *lbl = gtk_label_new("Zone de Test OCR");
    add_style_class(lbl, "title");
    gtk_box_pack_start(GTK_BOX(vbox), lbl, FALSE, FALSE, 0);

    // Conteneur Horizontal
    GtkWidget *hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 40);
    gtk_widget_set_halign(hbox, GTK_ALIGN_CENTER);
    gtk_box_pack_start(GTK_BOX(vbox), hbox, FALSE, FALSE, 0);

    // GAUCHE : Canvas (Card)
    GtkWidget *card_draw = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    add_style_class(card_draw, "card");
    gtk_box_pack_start(GTK_BOX(hbox), card_draw, FALSE, FALSE, 0);

    GtkWidget *lbl_act = gtk_label_new("Dessinez ici (32x32)");
    gtk_box_pack_start(GTK_BOX(card_draw), lbl_act, FALSE, FALSE, 0);

    GtkWidget *frame = gtk_frame_new(NULL);
    // Enlever la bordure par défaut du frame car on a la card
    gtk_frame_set_shadow_type(GTK_FRAME(frame), GTK_SHADOW_NONE);
    GtkWidget *da = gtk_drawing_area_new();
    gtk_widget_set_size_request(da, 320, 320);
    gtk_container_add(GTK_CONTAINER(frame), da);
    gtk_box_pack_start(GTK_BOX(card_draw), frame, FALSE, FALSE, 0);

    // DROITE : Résultat (Card)
    GtkWidget *card_res = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    add_style_class(card_res, "card");
    gtk_widget_set_size_request(card_res, 320,
                                350); // Même taille que le dessin
    gtk_box_pack_start(GTK_BOX(hbox), card_res, FALSE, FALSE, 0);

    GtkWidget *lbl_res_t = gtk_label_new("Résultat");
    add_style_class(lbl_res_t, "section-title");
    gtk_box_pack_start(GTK_BOX(card_res), lbl_res_t, FALSE, FALSE, 10);

    g_lbl_ocr_result = gtk_label_new("?");
    add_style_class(g_lbl_ocr_result, "big-letter");
    gtk_box_pack_start(GTK_BOX(card_res), g_lbl_ocr_result, TRUE, TRUE, 0);

    // Events canvas
    gtk_widget_add_events(da, GDK_BUTTON_PRESS_MASK | GDK_POINTER_MOTION_MASK);
    g_signal_connect(da, "draw", G_CALLBACK(on_canvas_draw), NULL);
    g_signal_connect(da, "configure-event", G_CALLBACK(on_canvas_configure),
                     NULL);
    g_signal_connect(da, "button-press-event",
                     G_CALLBACK(on_canvas_button_press), NULL);
    g_signal_connect(da, "motion-notify-event", G_CALLBACK(on_canvas_motion),
                     NULL);

    // Bouton Action
    GtkWidget *btn = gtk_button_new_with_label("Détecter la lettre");
    add_style_class(btn, "btn-primary");
    g_signal_connect(btn, "clicked", G_CALLBACK(on_btn_detect_letter_clicked),
                     NULL);

    // On met le bouton assez gros
    gtk_widget_set_size_request(btn, 200, 50);
    gtk_box_pack_start(GTK_BOX(vbox), btn, FALSE, FALSE, 10);

    GtkWidget *info =
        gtk_label_new("Clic gauche: Dessiner  •  Clic droit: Effacer");
    gtk_style_context_add_class(gtk_widget_get_style_context(info),
                                "dim-label");
    gtk_box_pack_start(GTK_BOX(vbox), info, FALSE, FALSE, 0);

    return vbox;
  }

  // --- MAIN SETUP ---

  static void activate(GtkApplication * app, gpointer user_data) {
    setlocale(LC_NUMERIC, "C");
    load_css();

    g_ocr_network = malloc(sizeof(Network));
    FILE *f = fopen("ocr.net", "r");
    if (f) {
      fclose(f);
      network_load(g_ocr_network, "ocr.net");
    } else {
      network_init(g_ocr_network, 32 * 32, 256, 26, 2);
    }

    GtkWidget *win = gtk_application_window_new(app);
    gtk_window_set_title(GTK_WINDOW(win), "Le Démêleur - OCR Suite");
    gtk_window_set_default_size(GTK_WINDOW(win), 1100, 750);

    GtkWidget *main_h = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    gtk_container_add(GTK_CONTAINER(win), main_h);

    g_stack = gtk_stack_new();
    gtk_stack_set_transition_type(GTK_STACK(g_stack),
                                  GTK_STACK_TRANSITION_TYPE_SLIDE_UP_DOWN);

    GtkWidget *sb = gtk_stack_sidebar_new();
    gtk_stack_sidebar_set_stack(GTK_STACK_SIDEBAR(sb), GTK_STACK(g_stack));
    gtk_widget_set_size_request(sb, 220, -1);

    gtk_box_pack_start(GTK_BOX(main_h), sb, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(main_h), g_stack, TRUE, TRUE, 0);

    gtk_stack_add_titled(GTK_STACK(g_stack), create_page_presentation(), "pres",
                         "Accueil");
    gtk_stack_add_titled(GTK_STACK(g_stack), create_page_recognition(), "reco",
                         "Analyse");
    gtk_stack_add_titled(GTK_STACK(g_stack), create_page_training(), "train",
                         "Entraînement"); // C'est ici
    gtk_stack_add_titled(GTK_STACK(g_stack), create_page_canvas(), "canva",
                         "Test Manuel");

    gtk_widget_show_all(win);
  }

  static void shutdown_app(GtkApplication * app, gpointer user_data) {
    if (g_current_pixbuf)
      g_clear_object(&g_current_pixbuf);
    if (g_ocr_network)
      network_free(g_ocr_network);
  }

  int main(int argc, char **argv) {
    GtkApplication *app =
        gtk_application_new("com.demeleur.app", G_APPLICATION_DEFAULT_FLAGS);
    g_signal_connect(app, "activate", G_CALLBACK(activate), NULL);
    g_signal_connect(app, "shutdown", G_CALLBACK(shutdown_app), NULL);
    int status = g_application_run(G_APPLICATION(app), argc, argv);
    g_object_unref(app);
    return status;
  }
