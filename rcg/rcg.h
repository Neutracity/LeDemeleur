#ifndef RCG_H
#define RCG_H

#include <gtk/gtk.h>

struct Blob {
    int minx;
    int miny;
    int maxx;
    int maxy;
};

struct Blob create_blob(int x, int y);
void add_blob(struct Blob **blobs, int *size, const struct Blob new_blob);
struct Blob delete_blob(struct Blob **blobs, int *size, int index);
int is_pixel_black(GdkPixbuf *pixbuf, int x, int y);
void add_pixel_to_blob(struct Blob *blob, int x, int y, int** grid, GdkPixbuf *pixbuf, int pixel_threshold);
int distanceSq(int x1, int y1, int x2, int y2);
int distanceSq_blob_point(struct Blob blob, int x, int y);
int distanceSq_blob_blob(struct Blob blob1, struct Blob blob2);
int area(struct Blob blob);
void stock_blob_as_word(struct Blob blob, struct Blob **blobs, int *blobs_size, struct Blob **word, int *word_size);
void draw_rectangle(cairo_t *cr, int x, int y, int width, int height, double r, double g, double b);
void rcg_pipeline(const char *image_path);

#endif
