#include <gtk/gtk.h>
#ifndef SOLVER_H
#define SOLVER_H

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
    Pixel *data;
} LetterGrid;

int findWord(char **grid, int rows, int columns, char *word, int r, int c, int dirX, int dirY, int *res);

int* searchWord(struct grid *g, char *word);

struct grid* create_grid(char* file_name);

char** create_word_list(char *file_name);

Pixel get_pixel(LetterGrid *g, int r, int c);

LetterGrid* load_grid_from_file(const char *filename);

void draw_solution(cairo_t *cr, Pixel p1, Pixel p2);


GdkPixbuf *solver_pipeline_pixbuf(char *grid_file, char *words_file, char *letter_coords_file, GdkPixbuf *source_pixbuf);GdkPixbuf *solver_pipeline_pixbuf(char *grid_file, char *words_file, char *letter_coords_file, GdkPixbuf *source_pixbuf);

#endif
