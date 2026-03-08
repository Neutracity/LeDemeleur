#include "rcg.h"
#include <err.h>
#include <gtk/gtk.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

// --- STRUCTURES & CONSTANTES ---

typedef struct {
    int x;
    int y;
} Point;

// Structure pour gérer les lignes de la grille
typedef struct {
    struct Blob *blobs;
    int count;
    int capacity;
    int avg_y;
} Row;

// --- FONCTIONS UTILITAIRES ---

struct Blob create_blob(int x, int y) {
    struct Blob blob;
    blob.minx = x;
    blob.miny = y;
    blob.maxx = x;
    blob.maxy = y;
    return blob;
}

int blob_width(struct Blob b) { return b.maxx - b.minx + 1; }
int blob_height(struct Blob b) { return b.maxy - b.miny + 1; }
int blob_area(struct Blob b) { return blob_width(b) * blob_height(b); }
int blob_center_x(struct Blob b) { return (b.minx + b.maxx) / 2; }
int blob_center_y(struct Blob b) { return (b.miny + b.maxy) / 2; }

// Distance euclidienne au carré entre les centres de deux blobs
double dist_sq_center(struct Blob b1, struct Blob b2) {
    double dx = blob_center_x(b1) - blob_center_x(b2);
    double dy = blob_center_y(b1) - blob_center_y(b2);
    return dx*dx + dy*dy;
}

// Vérifie si un pixel est noir (ou couleur d'intérêt)
int is_pixel_interest(GdkPixbuf *pixbuf, int x, int y) {
    guchar *pixels = gdk_pixbuf_get_pixels(pixbuf);
    int rowstride = gdk_pixbuf_get_rowstride(pixbuf);
    int n_channels = gdk_pixbuf_get_n_channels(pixbuf);
    guchar *p = pixels + y * rowstride + x * n_channels;
    
    // On suppose une image binarisée ou noir sur blanc.
    // Si R, G et B sont faibles (< 128), c'est du noir (encre).
    return (p[0] < 128); 
}

void save_blob_png(GdkPixbuf *src, struct Blob b, const char *filename) {
    // Ajout d'une petite marge (padding) pour aider l'OCR
    int w = gdk_pixbuf_get_width(src);
    int h = gdk_pixbuf_get_height(src);
    
    int pad = 2;
    int x = (b.minx > pad) ? b.minx - pad : 0;
    int y = (b.miny > pad) ? b.miny - pad : 0;
    int bw = ((b.maxx + pad) < w) ? (b.maxx - b.minx + 1 + 2*pad) : (w - x);
    int bh = ((b.maxy + pad) < h) ? (b.maxy - b.miny + 1 + 2*pad) : (h - y);

    if (bw <= 0 || bh <= 0) return;

    GdkPixbuf *sub = gdk_pixbuf_new_subpixbuf(src, x, y, bw, bh);
    gdk_pixbuf_save(sub, filename, "png", NULL, NULL);
    g_object_unref(sub);
}

// Dessin de rectangles pour le debug (Cairo)
void draw_debug_rect(cairo_t *cr, struct Blob b, double r, double g, double bl) {
    cairo_set_source_rgb(cr, r, g, bl);
    cairo_set_line_width(cr, 2);
    cairo_rectangle(cr, b.minx, b.miny, blob_width(b), blob_height(b));
    cairo_stroke(cr);
}

// --- 1. FLOOD FILL ITERATIF (Extraction des Blobs) ---

void extract_connected_component(struct Blob *blob, int start_x, int start_y, 
                                 int *visited, int w, int h, GdkPixbuf *pb) {
    // Allocation dynamique d'une pile pour éviter Stack Overflow
    Point *stack = malloc(w * h * sizeof(Point));
    if (!stack) errx(1, "Out of memory");
    int top = 0;

    stack[top++] = (Point){start_x, start_y};
    visited[start_y * w + start_x] = 1;

    while (top > 0) {
        Point p = stack[--top];
        
        // Mise à jour des bornes du blob
        if (p.x < blob->minx) blob->minx = p.x;
        if (p.x > blob->maxx) blob->maxx = p.x;
        if (p.y < blob->miny) blob->miny = p.y;
        if (p.y > blob->maxy) blob->maxy = p.y;

        // 8-connexité pour ne pas couper les lettres diagonales
        for (int dy = -1; dy <= 1; dy++) {
            for (int dx = -1; dx <= 1; dx++) {
                if (dx == 0 && dy == 0) continue;
                
                int nx = p.x + dx;
                int ny = p.y + dy;

                if (nx >= 0 && nx < w && ny >= 0 && ny < h) {
                    int idx = ny * w + nx;
                    if (!visited[idx] && is_pixel_interest(pb, nx, ny)) {
                        visited[idx] = 1;
                        stack[top++] = (Point){nx, ny};
                    }
                }
            }
        }
    }
    free(stack);
}

// --- 2. STATISTIQUES ET FILTRAGE ---

int compare_ints(const void *a, const void *b) { return (*(int*)a - *(int*)b); }

// Récupère la médiane d'une dimension (0=Height, 1=Width, 2=Area)
double get_median_stat(struct Blob *blobs, int size, int mode) {
    if (size == 0) return 0;
    int *vals = malloc(size * sizeof(int));
    for(int i=0; i<size; i++) {
        if (mode == 0) vals[i] = blob_height(blobs[i]);
        else if (mode == 1) vals[i] = blob_width(blobs[i]);
        else vals[i] = blob_area(blobs[i]);
    }
    qsort(vals, size, sizeof(int), compare_ints);
    double med = vals[size/2];
    free(vals);
    return med;
}

// Filtre robuste : Enlève le bruit, les cadres et les dessins
// Conserve les "I" grâce à une logique d'écart-type adaptée
void filter_blobs(struct Blob **blobs, int *size, int img_w, int img_h) {
    if (*size == 0) return;

    double med_h = get_median_stat(*blobs, *size, 0);
    double med_area = get_median_stat(*blobs, *size, 2);

    struct Blob *clean = malloc(*size * sizeof(struct Blob));
    int clean_count = 0;

    for (int i = 0; i < *size; i++) {
        struct Blob b = (*blobs)[i];
        int w = blob_width(b);
        int h = blob_height(b);
        int a = blob_area(b);

        // 1. Rejet des cadres et objets géants (> 50% de l'image)
        if (w > img_w * 0.5 || h > img_h * 0.5) continue;

        // 2. Rejet du bruit minuscule (< 10% de l'aire médiane)
        // Attention : le point sur le i est petit, on espère que preprocessing l'a collé
        // ou que le flood fill l'a attrapé. Sinon ce seuil est prudent.
        if (a < med_area * 0.1) continue;

        // 3. Analyse de la hauteur (Critère principal pour une ligne de texte)
        // Une lettre doit avoir une hauteur "comparable" à la médiane.
        // Tolérance : entre 50% et 200% de la médiane (pour gérer majuscules/minuscules/I/W)
        if (h < med_h * 0.5 || h > med_h * 2.5) continue;

        // 4. Protection du "I" sur la largeur
        // On ne rejette pas les objets fins SI ils ont la bonne hauteur !
        // On rejette seulement les lignes horizontales très plates (ex: soulignement)
        double ratio = (double)w / (double)h;
        if (ratio > 5.0) continue; // Ligne très plate

        clean[clean_count++] = b;
    }

    free(*blobs);
    *blobs = clean;
    *size = clean_count;
    printf("[Info] Filtrage : %d blobs conservés (Médiane H: %.1f)\n", clean_count, med_h);
}

// --- 3. CLUSTERING SPATIAL (Séparation Grille / Mots) ---

// Fusionne les groupes (Union-Find ou BFS simple)
// Ici BFS simple : On prend un blob non visité, on prend tous ses voisins proches, et on répète.
void spatial_clustering(struct Blob *blobs, int size, 
                        struct Blob **grid_out, int *grid_count,
                        struct Blob **words_out, int *word_count) {
    
    if (size == 0) return;

    int *labels = calloc(size, sizeof(int));
    int current_label = 0;
    
    // Distance max pour considérer deux lettres comme "proches" (voisins de mots/grille)
    // Environ 2.5 fois la hauteur d'une lettre (permet un espacement large dans la grille)
    double med_h = get_median_stat(blobs, size, 0);
    double threshold_dist = med_h * 3.0; 

    // Parcours
    for (int i = 0; i < size; i++) {
        if (labels[i] != 0) continue;
        
        current_label++;
        labels[i] = current_label;
        
        // Pile pour le BFS local
        int *stack = malloc(size * sizeof(int));
        int top = 0;
        stack[top++] = i;

        while(top > 0) {
            int curr_idx = stack[--top];
            struct Blob b1 = blobs[curr_idx];

            for(int j=0; j<size; j++) {
                if (labels[j] == 0) {
                    struct Blob b2 = blobs[j];
                    
                    // Distance centre à centre approximative ou distance bords
                    // Simplification : distance des centres au carré comparée au seuil au carré
                    // Pour être plus précis : distance de Chebyshev ou Manhattan entre boites
                    int dist_x = abs(blob_center_x(b1) - blob_center_x(b2));
                    int dist_y = abs(blob_center_y(b1) - blob_center_y(b2));
                    
                    // Si proche en X ou en Y (connexité 8 directions grossière)
                    if (dist_x < threshold_dist && dist_y < threshold_dist) {
                        labels[j] = current_label;
                        stack[top++] = j;
                    }
                }
            }
        }
        free(stack);
    }

    // Compter la population de chaque cluster
    int *pop = calloc(current_label + 1, sizeof(int));
    for(int i=0; i<size; i++) pop[labels[i]]++;

    // Trouver le cluster dominant (La Grille)
    int max_pop = 0;
    int grid_label = -1;
    for(int i=1; i<=current_label; i++) {
        if(pop[i] > max_pop) {
            max_pop = pop[i];
            grid_label = i;
        }
    }

    // Séparer
    *grid_out = malloc(size * sizeof(struct Blob));
    *words_out = malloc(size * sizeof(struct Blob));
    *grid_count = 0;
    *word_count = 0;

    for(int i=0; i<size; i++) {
        if (labels[i] == grid_label) {
            (*grid_out)[(*grid_count)++] = blobs[i];
        } else {
            // Pour les mots, on ignore les lettres isolées (bruit résiduel)
            // Un mot a au moins 2 lettres
            if (pop[labels[i]] >= 2) {
                (*words_out)[(*word_count)++] = blobs[i];
            }
        }
    }

    free(labels);
    free(pop);
    printf("[Info] Clustering : Grille detectée (%d lettres), Mots detectés (%d lettres)\n", *grid_count, *word_count);
}

// --- 4. ALIGNEMENT DE LA GRILLE (ROW SNAPPING) ---

int compare_blobs_y(const void *a, const void *b) {
    return blob_center_y(*(struct Blob*)a) - blob_center_y(*(struct Blob*)b);
}
int compare_blobs_x(const void *a, const void *b) {
    return (*(struct Blob*)a).minx - (*(struct Blob*)b).minx;
}

// Trie les blobs de la grille en lignes logiques
void sort_grid_blobs(struct Blob **blobs_ptr, int count, int *rows_found, int *cols_found) {
    if (count == 0) return;
    struct Blob *blobs = *blobs_ptr;

    // 1. Tri initial par Y
    qsort(blobs, count, sizeof(struct Blob), compare_blobs_y);

    // 2. Hauteur médiane pour déterminer la tolérance de ligne
    double med_h = get_median_stat(blobs, count, 0);
    int row_tolerance = (int)(med_h * 0.5); 

    // 3. Création des rangées (Buckets)
    // On alloue max possible (count) rangées
    Row *rows = calloc(count, sizeof(Row));
    int num_rows = 0;

    // Initialisation première ligne
    rows[0].blobs = malloc(count * sizeof(struct Blob));
    rows[0].blobs[0] = blobs[0];
    rows[0].count = 1;
    rows[0].avg_y = blob_center_y(blobs[0]);
    num_rows = 1;

    for (int i = 1; i < count; i++) {
        int cy = blob_center_y(blobs[i]);
        
        // Est-ce que ce blob appartient à la dernière ligne créée ?
        // On vérifie si son centre Y est proche de la moyenne Y de la ligne
        if (abs(cy - rows[num_rows-1].avg_y) < row_tolerance) {
            Row *r = &rows[num_rows-1];
            r->blobs[r->count++] = blobs[i];
            // Mettre à jour la moyenne Y glissante (pour suivre une ligne qui penche un peu)
            r->avg_y = (r->avg_y * (r->count - 1) + cy) / r->count;
        } else {
            // Nouvelle ligne
            rows[num_rows].blobs = malloc(count * sizeof(struct Blob));
            rows[num_rows].blobs[0] = blobs[i];
            rows[num_rows].count = 1;
            rows[num_rows].avg_y = cy;
            num_rows++;
        }
    }

    // 4. Tri X à l'intérieur de chaque ligne et Reconstitution
    struct Blob *sorted = malloc(count * sizeof(struct Blob));
    int idx = 0;
    int max_cols = 0;

    for (int i = 0; i < num_rows; i++) {
        qsort(rows[i].blobs, rows[i].count, sizeof(struct Blob), compare_blobs_x);
        if (rows[i].count > max_cols) max_cols = rows[i].count;
        
        for (int j = 0; j < rows[i].count; j++) {
            sorted[idx++] = rows[i].blobs[j];
        }
        free(rows[i].blobs);
    }
    
    free(*blobs_ptr);
    *blobs_ptr = sorted;
    free(rows);

    *rows_found = num_rows;
    *cols_found = max_cols;
    printf("[Info] Grille alignée : %d lignes, ~%d colonnes.\n", num_rows, max_cols);
}

// --- 5. RECONSTITUTION DES MOTS ---

// Regroupe les lettres éparses en mots basés sur la proximité
void process_words(struct Blob *blobs, int count, GdkPixbuf *pixbuf) {
    if (count == 0) return;

    // On utilise la même logique que clustering mais avec un seuil plus strict
    // Les lettres d'un mot sont très proches.
    double med_h = get_median_stat(blobs, count, 0);
    double word_spacing = med_h * 1.5; 

    // Étiquetage
    int *labels = calloc(count, sizeof(int));
    int current_label = 0;

    // Tri initial par Y puis X pour faciliter le groupement naturel
    qsort(blobs, count, sizeof(struct Blob), compare_blobs_y);

    for (int i = 0; i < count; i++) {
        if (labels[i] != 0) continue;
        current_label++;
        labels[i] = current_label;

        // Recherche naïve des voisins (complexité O(N^2) mais N est petit ici)
        // On répète tant qu'on ajoute des éléments (approche gloutonne)
        int changed = 1;
        while(changed) {
            changed = 0;
            for (int a = 0; a < count; a++) {
                if (labels[a] == current_label) {
                    for (int b = 0; b < count; b++) {
                        if (labels[b] == 0) {
                            // Distance entre blobs
                            double d = dist_sq_center(blobs[a], blobs[b]);
                            if (d < word_spacing * word_spacing) {
                                labels[b] = current_label;
                                changed = 1;
                            }
                        }
                    }
                }
            }
        }
    }

    // Export des mots
    int word_idx = 0;
    for (int l = 1; l <= current_label; l++) {
        // Collecter les lettres de ce mot
        struct Blob word_blobs[100]; // Max 100 lettres par mot
        int wb_count = 0;

        for (int i = 0; i < count; i++) {
            if (labels[i] == l) {
                word_blobs[wb_count++] = blobs[i];
                if (wb_count >= 100) break;
            }
        }

        // On ignore les mots < 2 lettres (bruit)
        if (wb_count < 2) continue;

        // Trier les lettres du mot (gauche -> droite)
        qsort(word_blobs, wb_count, sizeof(struct Blob), compare_blobs_x);

        // Sauvegarder
        for (int k = 0; k < wb_count; k++) {
            char fname[256];
            snprintf(fname, sizeof(fname), "letters/word_%d_letter_%d.png", word_idx, k);
            save_blob_png(pixbuf, word_blobs[k], fname);
        }
        word_idx++;
    }
    free(labels);
    printf("[Info] Mots extraits : %d mots trouvés.\n", word_idx);
}

// --- 6. PIPELINE PRINCIPALE ---

void rcg_pipeline(const char *image_path) {
    printf("=== DÉBUT RCG PIPELINE ===\nFichier: %s\n", image_path);

    // 1. Chargement
    GError *err = NULL;
    GdkPixbuf *pixbuf = gdk_pixbuf_new_from_file(image_path, &err);
    if (!pixbuf) errx(1, "Erreur chargement image: %s", err->message);

    int w = gdk_pixbuf_get_width(pixbuf);
    int h = gdk_pixbuf_get_height(pixbuf);

    // 2. Détection des Blobs (Composantes connexes)
    int *visited = calloc(w * h, sizeof(int));
    struct Blob *blobs = NULL;
    int size = 0;

    // Parcours de l'image
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            int idx = y * w + x;
            if (!visited[idx] && is_pixel_interest(pixbuf, x, y)) {
                struct Blob b = create_blob(x, y);
                extract_connected_component(&b, x, y, visited, w, h, pixbuf);
                
                blobs = realloc(blobs, (size + 1) * sizeof(struct Blob));
                blobs[size++] = b;
            }
        }
    }
    free(visited);
    
    // 3. Filtrage (Stats)
    filter_blobs(&blobs, &size, w, h);

    // 4. Clustering (Grille vs Reste)
    struct Blob *grid_blobs = NULL;
    struct Blob *word_blobs = NULL;
    int grid_count = 0;
    int word_count = 0;
    spatial_clustering(blobs, size, &grid_blobs, &grid_count, &word_blobs, &word_count);

    // 5. Alignement de la Grille
    int rows = 0, cols = 0;
    sort_grid_blobs(&grid_blobs, grid_count, &rows, &cols);

    // 6. Nettoyage Dossier & Export
    system("rm -rf letters");
    system("mkdir -p letters");
    FILE *f_coords = fopen("coordinates.txt", "w");
    if (!f_coords) warn("Impossible de créer coordinates.txt");

    // Export Grille
    int current_row = 0;
    int current_col = 0;
    // On doit reconstruire les indices (row, col) proprement
    // Comme c'est trié par lignes puis colonnes, on itère.
    // Pour gérer les trous, on pourrait comparer les X, mais ici on exporte séquentiellement
    // en supposant que la détection est parfaite (selon ta demande).
    
    // Pour que l'export (x,y) soit cohérent avec la structure visuelle :
    if (grid_count > 0) {
        // Recalcul des indices basé sur le tri Row-Snapping effectué
        // L'algorithme sort_grid_blobs a déjà mis les blobs dans l'ordre de lecture
        // On va juste incrémenter col jusqu'à ce que Y change drastiquement
        
        int row_idx = 0;
        int col_idx = 0;
        int last_cy = blob_center_y(grid_blobs[0]);
        double med_h = get_median_stat(grid_blobs, grid_count, 0);

        for(int i=0; i<grid_count; i++) {
            int cy = blob_center_y(grid_blobs[i]);
            
            // Changement de ligne ?
            if (abs(cy - last_cy) > med_h * 0.5) {
                row_idx++;
                col_idx = 0;
                last_cy = cy;
            }

            char fname[256];
            snprintf(fname, sizeof(fname), "letters/grid_letter_%d_%d.png", row_idx, col_idx);
            save_blob_png(pixbuf, grid_blobs[i], fname);
            
            if (f_coords) {
                fprintf(f_coords, "%d_%d : %d %d\n", row_idx, col_idx, 
                        grid_blobs[i].minx, grid_blobs[i].miny);
            }
            col_idx++;
        }
    }

    if (f_coords) fclose(f_coords);

    // 7. Traitement des Mots
    process_words(word_blobs, word_count, pixbuf);

    // 8. Génération Image Debug
    cairo_surface_t *surf = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, w, h);
    cairo_t *cr = cairo_create(surf);
    
    // Fond image originale
    gdk_cairo_set_source_pixbuf(cr, pixbuf, 0, 0);
    cairo_paint(cr);

    // Grille en VERT
    for(int i=0; i<grid_count; i++) draw_debug_rect(cr, grid_blobs[i], 0, 1, 0);
    
    // Mots en BLEU
    for(int i=0; i<word_count; i++) draw_debug_rect(cr, word_blobs[i], 0, 0, 1);
    
    // (Les blobs rejetés ne sont plus en mémoire, donc non dessinés, ce qui nettoie l'image)

    cairo_surface_write_to_png(surf, "debug_grid.png");
    cairo_destroy(cr);
    cairo_surface_destroy(surf);

    // Cleanup
    free(blobs);
    free(grid_blobs);
    free(word_blobs);
    g_object_unref(pixbuf);

    printf("=== FIN RCG PIPELINE ===\n");
}
