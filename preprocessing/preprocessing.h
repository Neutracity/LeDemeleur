#include <gtk/gtk.h>

#ifndef PREPROCESSING_H
#define PREPROCESSING_H

typedef struct {
    double bestTheta;
    int maxVotes;
} HoughResult;

GtkWidget* open_window(const char *titre, int largeur, int hauteur);

GtkWidget* load_pic(const char *file_name);

GtkWidget* turn_gray(GtkWidget *image);

int compare_guchar(const void *a, const void *b);

void median_filter(guchar *pixels, int w, int h, int rowstride, int n_channels);

void maximize_contrast(guchar *pixels, int width, int height, int rowstride, int n_channels);

GtkWidget* otsu(GtkWidget *image);

GtkWidget* edgeDetection(GtkWidget* image);

HoughResult houghTransform(GtkWidget* edgeImage);

void bilinear_interpolation(guchar *pixels, int n_channels, int rowstride, double x, double y, guchar *r, guchar *g, guchar *b);

GtkWidget* rotate(GtkWidget *image, double angle_degrees);

void compute_integral_images(guchar *pixels, int w, int h, int rowstride, int n_channels, double *sum, double *sq_sum);

GtkWidget* sauvola_threshold(GtkWidget *image);

int count_component_pixels(guchar *pixels, int *visited, int x, int y, int w, int h, int rowstride, int n_channels);

void erase_component(guchar *pixels, int x, int y, int w, int h, int rowstride, int n_channels);

void filter_small_components(guchar *pixels, int w, int h, int rowstride, int n_channels);

void preprocess_pipeline(char*);

#endif
