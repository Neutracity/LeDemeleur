#include <cairo.h> // Pour le dessin
#include <err.h>
#include <gtk/gtk.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "solver.h"

/*
struct grid
{
    char** grid;
    int rows;
    int columns;
};

typedef struct {
    int x;
    int y;
} Pixel;

typedef struct {
    int rows;
    int cols;
    Pixel *data; // Pointeur vers le tableau de données
} LetterGrid;
*/

int findWord(char **grid, int rows, int columns, char *word, int r, int c,
             int dirX, int dirY, int *res) {
  if (*word == 0) {
    res[2] = c - dirY;
    res[3] = r - dirX;
    return 1;
  }

  char curr = *word;
  if ('a' <= curr && curr <= 'z')
    curr = curr - 'a' + 'A';
  else if (!('A' <= curr && curr <= 'Z'))
    errx(EXIT_FAILURE, "Word must be composed of letters only");

  if (0 <= r && r < rows && 0 <= c && c < columns && curr == (grid[r])[c])
    return findWord(grid, rows, columns, word + 1, r + dirX, c + dirY, dirX,
                    dirY, res);

  return 0;
}

int *searchWord(struct grid *g, char *word) {
  // printf("c = %i\n", max_columns);
  //  Directions
  int x[8] = {-1, -1, -1, 0, 0, 1, 1, 1};
  int y[8] = {-1, 0, 1, -1, 1, -1, 0, 1};

  // Search the first letter of the word in the grid
  int *res = calloc(4, sizeof(int));
  int b = 0;
  for (int r = 0; r < g->rows; r++) {
    for (int c = 0; c < g->columns; c++) {
      char curr = *word;
      if ('a' <= curr && curr <= 'z')
        curr = curr - 'a' + 'A';
      else if (!('A' <= curr && curr <= 'Z')) {
        /*
        free(all_char);
        free(res);
        for (int z = 0; z < rows; z++)
            free(grid[z]);
        free(grid);
        */
        errx(EXIT_FAILURE, "Word must be composed of letters only");
      }

      if ((g->grid[r])[c] == curr) {
        for (size_t k = 0; k < 8; k++) {
          if (findWord(g->grid, g->rows, g->columns, word + 1, r + x[k],
                       c + y[k], x[k], y[k], res) == 1) {
            b = 1;
            res[0] = c;
            res[1] = r;
            break;
          }
        }
      }
    }
  }

  if (b == 0)
    printf("Not found\n");
  else
    printf("(%i,%i)(%i,%i)\n", res[0], res[1], res[2], res[3]);

  // Free
  // for (int j = 0; j < rows; j++)
  // free(grid[j]);

  // free(res);
  // free(all_char);
  // free(grid);

  return res;
}

struct grid *create_grid(char *file_name) {
  FILE *file = fopen(file_name, "r");

  if (file == NULL)
    errx(EXIT_FAILURE, "Failed to open the file provided");

  char *rows_s = calloc(2, sizeof(char));
  char *columns_s = calloc(2, sizeof(char));

  char ch;
  size_t i = 0;
  while ((ch = fgetc(file)) != ' ') {
    rows_s[i] = ch;
    i++;
  }

  i = 0;

  while ((ch = fgetc(file)) != '\n') {
    columns_s[i] = ch;
    i++;
  }

  int rows = atoi(rows_s);
  int columns = atoi(columns_s);

  free(rows_s);
  free(columns_s);

  if (rows == 0 || columns == 0)
    errx(EXIT_FAILURE, "Problem in dimensions");

  if (rows < 5 || columns < 5) {
    errx(EXIT_FAILURE, "Grid must have at least 5 rows and 5 columns");
  }

  char **grid = calloc(rows, sizeof(char *));
  int y = 0;
  int x = 0;

  while ((ch = fgetc(file)) != EOF) {
    if (y >= rows)
      errx(EXIT_FAILURE, "Too much lines");

    grid[y] = calloc(columns + 1, sizeof(char));
    x = 0;

    while (ch != '\n') {
      if (x >= columns)
        errx(EXIT_FAILURE, "A line is too long");

      (grid[y])[x] = ch;
      ch = fgetc(file);
      x++;
    }
    (grid[y])[x] = 0;

    y++;
  }

  fclose(file);

  struct grid *g = malloc(sizeof(struct grid));
  if (g == NULL) {
    free(grid);
    errx(EXIT_FAILURE, "Allocation failure");
  }

  g->grid = grid;
  g->rows = rows;
  g->columns = columns;

  return g;
}

char **create_word_list(char *file_name) {
  FILE *filecount = fopen(file_name, "r");

  if (filecount == NULL)
    errx(EXIT_FAILURE, "Failed to open the file provided");

  char ch;
  int sizes[30] = {0};
  size_t count = 0;
  int i = 0;
  while ((ch = fgetc(filecount)) != EOF) {
    sizes[i] = 0;

    if (ch != '\n' && ch != EOF) {
      count++;

      while (ch != '\n' && ch != EOF) {
        sizes[i] += 1;
        ch = fgetc(filecount);
      }

      i++;
    }
  }

  fclose(filecount);

  if (count == 0)
    errx(EXIT_FAILURE, "File does not countain any character !");

  FILE *file = fopen(file_name, "r");

  if (file == NULL)
    errx(EXIT_FAILURE, "Failed to open the file provided");

  char **words = calloc(count + 1, sizeof(char *));
  i = 0;

  while ((ch = fgetc(file)) != EOF) {
    words[i] = calloc(sizes[i] + 1, sizeof(char));
    int j = 0;
    while (ch != '\n' && ch != EOF) {
      (words[i])[j] = ch;
      ch = fgetc(file);
      j++;
    }
    (words[i])[j] = 0;
    i++;
  }
  words[count] = malloc(sizeof(char));
  (words[count])[0] = 0;

  fclose(file);

  return words;
}

Pixel get_pixel(LetterGrid *g, int r, int c) {
  if (r < 0 || r >= g->rows || c < 0 || c >= g->cols) {
    Pixel error = {-1, -1};
    return error;
  }
  return g->data[r * g->cols + c];
}

LetterGrid *load_grid_from_file(const char *filename) {
  FILE *f = fopen(filename, "r");
  if (!f) {
    perror("Erreur d'ouverture du fichier");
    return NULL;
  }

  int r, c, x, y;
  int max_r = 0, max_c = 0;

  while (fscanf(f, "%d_%d : %d %d", &r, &c, &x, &y) == 4) {
    if (r > max_r)
      max_r = r;
    if (c > max_c)
      max_c = c;
  }

  int rows = max_r + 1;
  int cols = max_c + 1;

  LetterGrid *grid = malloc(sizeof(LetterGrid));
  grid->rows = rows;
  grid->cols = cols;
  grid->data = malloc(rows * cols * sizeof(Pixel));

  rewind(f);
  while (fscanf(f, "%d_%d : %d %d", &r, &c, &x, &y) == 4) {
    int index = r * cols + c;
    grid->data[index].x = x;
    grid->data[index].y = y;
  }

  fclose(f);
  return grid;
}

void draw_solution(cairo_t *cr, Pixel p1, Pixel p2) {
  double r = (double)rand() / RAND_MAX;
  double g = (double)rand() / RAND_MAX;
  double b = (double)rand() / RAND_MAX;
  double alpha = 0.6;

  cairo_set_source_rgba(cr, r, g, b, alpha);

  cairo_set_line_width(cr, 20.0);
  cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);

  cairo_move_to(cr, p1.x, p1.y);
  cairo_line_to(cr, p2.x, p2.y);
  cairo_stroke(cr);
}

GdkPixbuf *solver_pipeline_pixbuf(char *grid_file, char *words_file,
                                  char *letter_coords_file, GdkPixbuf *source_pixbuf) {
  struct grid *g = create_grid(grid_file);
  char **words = create_word_list(words_file);
  LetterGrid *lg = load_grid_from_file(letter_coords_file);

  // 1. Copie du pixbuf source pour ne pas modifier l'original si besoin, 
  // ou on travaille dessus directement. Ici on copie pour la propreté.
  GdkPixbuf *pixbuf = gdk_pixbuf_copy(source_pixbuf);

  // Gestion Alpha
  if (!gdk_pixbuf_get_has_alpha(pixbuf)) {
    GdkPixbuf *alpha_buf = gdk_pixbuf_add_alpha(pixbuf, FALSE, 0, 0, 0);
    g_object_unref(pixbuf);
    pixbuf = alpha_buf;
  }

  int width = gdk_pixbuf_get_width(pixbuf);
  int height = gdk_pixbuf_get_height(pixbuf);

  // 2. Création surface Cairo
  cairo_surface_t *surface = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, width, height);
  cairo_t *cr = cairo_create(surface);

  gdk_cairo_set_source_pixbuf(cr, pixbuf, 0, 0);
  cairo_paint(cr);

  // 3. Résolution
  int i = 0;
  while ((words[i])[0] != 0) {
    int *wc = searchWord(g, words[i]);

    if (wc != NULL) {
        // Coordonnées dans la grille (Col, Row)
        // wc[0]=c1, wc[1]=r1, wc[2]=c2, wc[3]=r2
        Pixel p1 = get_pixel(lg, wc[1], wc[0]);
        Pixel p2 = get_pixel(lg, wc[3], wc[2]);

        if ((p1.x != -1 && p1.y != -1) && (p2.x != -1 && p2.y != -1)) {
            draw_solution(cr, p1, p2);
        }
        free(wc);
    }
    i++;
  }

  cairo_destroy(cr);

  // 4. Récupération du résultat
  GdkPixbuf *final_pb = gdk_pixbuf_get_from_surface(surface, 0, 0, width, height);
  
  // Nettoyage
  cairo_surface_destroy(surface);
  g_object_unref(pixbuf); // On libère la copie intermédiaire
  
  // Free structures (comme avant)
  for (int x = 0; x < g->rows; x++) free(g->grid[x]);
  free(g->grid);
  free(g);
  int c = 0;
  while ((words[c])[0] != 0) { free(words[c]); c++; }
  free(words);
  free(lg->data);
  free(lg);

  return final_pb;
}
