#include "matrix.h"
#include <err.h>
#include <gdk-pixbuf/gdk-pixbuf.h>
#include <glib.h>
#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>

Matrix *matrix_init(Matrix **A, size_t height, size_t width) {
  (*A) = malloc(sizeof(Matrix));
  (*A)->height = height;
  (*A)->width = width;
  (*A)->m = malloc(height * width * sizeof(double));
  return *A;
}

void matrix_init_he(Matrix *A) {
  double n_in = (double)A->width;
  double limit = sqrt(6.0 / n_in);
  for (size_t i = 0; i < A->width * A->height; i++) {
    double r = (double)rand() / (double)RAND_MAX;
    A->m[i] = (r * 2 * limit) - limit;
  }
}

Matrix *matrix_zero(Matrix *A) {
  for (size_t i = 0; i < A->width * A->height; i++)
    A->m[i] = 0;
  return A;
}

Matrix *matrix_rand(Matrix *A) {
  for (size_t i = 0; i < A->width * A->height; i++)
    if (rand() % 2) {
      A->m[i] = -(((double)(rand() % 10000)) / 10000);
    } else {
      A->m[i] = (((double)(rand() % 10000)) / 10000);
    }
  return A;
}

Matrix *matrix_id(Matrix *A) {
  for (size_t i = 0; i < A->height; i++) {
    for (size_t j = 0; j < A->width; j++) {
      if (i == j)
        A->m[i * A->width + j] = 1;
      else
        A->m[i * A->width + j] = 0;
    }
  }
  return A;
}

Matrix *matrix_applyall(Matrix *A, double (*fptr)(double)) {
  for (size_t i = 0; i < A->height * A->width; i++) {
    A->m[i] = fptr(A->m[i]);
  }
  return A;
}

char matrix_restoletter(Matrix *A) {
  char maxi = 0;
  double max = A->m[0];
  for (size_t i = 1; i < A->height * A->width; i++) {
    if (max < A->m[i]) {
      maxi = i;
      max = A->m[i];
    }
  }
  // if (max > 0.4) {
    return maxi + 'A';
  // } else
  //   return '*';
}

Matrix *matrix_map(Matrix *A, double (*fptr)(double)) {
  Matrix *C;
  matrix_init(&C, A->height, A->width);
  for (size_t i = 0; i < A->height * A->width; i++) {
    C->m[i] = fptr(A->m[i]);
  }
  return C;
}

Matrix *matrix_byproduct(Matrix *A, Matrix *B) {
  if (A->height != B->height || A->width != B->width) {
    matrix_print(A);
    matrix_print(B);
    errx(EXIT_FAILURE, "Byproduct: Wrong dimension");
  }
  Matrix *C;
  matrix_init(&C, A->height, A->width);
  for (size_t i = 0; i < A->height * A->width; i++) {
    C->m[i] = A->m[i] * B->m[i];
  }
  return C;
}

Matrix *matrix_hardcopy(Matrix *A) {
  Matrix *C;
  matrix_init(&C, A->height, A->width);
  for (size_t i = 0; i < A->height * A->width; i++) {
    C->m[i] = A->m[i];
  }
  return C;
}

Matrix *matrix_transpose(Matrix *A) {
  Matrix *C;
  matrix_init(&C, A->width, A->height);
  for (size_t i = 0; i < A->height; i++) {
    for (size_t j = 0; j < A->width; j++) {
      C->m[j * C->width + i] = A->m[i * A->width + j];
    }
  }
  return C;
}

Matrix *matrix_add(Matrix *A, Matrix *B) {
  if (A == NULL || B == NULL)
    errx(1, "matrix_add: Input matrix is NULL");
  if (A->height != B->height || A->width != B->width) {
    printf("These matrix pose probleme :\n");
    matrix_print(A);
    matrix_print(B);
    errx(EXIT_FAILURE, "Add: Wrong dimension A: %lux%lu B: %lux%lu", A->height,
         A->width, B->height, B->width);
  }
  Matrix *C;
  matrix_init(&C, A->height, A->width);
  for (size_t i = 0; i < A->height * A->width; i++) {
    C->m[i] = A->m[i] + B->m[i];
  }
  return C;
}

void matrix_add_inplace(Matrix *A, Matrix *B) {
  for (size_t i = 0; i < A->height * A->width; i++) {
    A->m[i] += B->m[i];
  }
}

Matrix *matrix_diff(Matrix *A, Matrix *B) {
  if (A->height != B->height || A->width != B->width) {
    printf("These matrix pose probleme :\n");
    matrix_print(A);
    matrix_print(B);
    errx(EXIT_FAILURE, "Add: Wrong dimension");
  }
  Matrix *C;
  matrix_init(&C, A->height, A->width);
  for (size_t i = 0; i < A->height * A->width; i++) {
    C->m[i] = A->m[i] - B->m[i];
  }
  return C;
}

Matrix *matrix_dotproduct(Matrix *A, Matrix *B) {
  if (A->height == 0 || A->width == 0 || B->width == 0 || B->height == 0 ||
      A->width != B->height) {
    printf("These matrix pose probleme :\n");
    matrix_print(A);
    matrix_print(B);
    errx(EXIT_FAILURE, "Dot Product: Wrong dimension");
  }
  Matrix *C;
  matrix_init(&C, A->height, B->width);
  for (size_t i = 0; i < C->height * C->width; i++)
    C->m[i] = 0;
  for (size_t i = 0; i < A->height; i++) {
    for (size_t k = 0; k < A->width; k++) {
      double r = A->m[i * A->width + k];
      for (size_t j = 0; j < B->width; j++) {
        C->m[i * C->width + j] += r * B->m[k * B->width + j];
      }
    }
  }
  return C;
}

void matrix_free(Matrix *A) {
  free(A->m);
  free(A);
}

Matrix *matrix_mult(Matrix *A, double x) {
  Matrix *C;
  matrix_init(&C, A->height, A->width);
  for (size_t i = 0; i < A->height * A->width; i++) {
    C->m[i] = A->m[i] * x;
  }
  return C;
}

void matrix_print(Matrix *A) {
  if (A == NULL)
    errx(EXIT_FAILURE, "Matrix is null");
  for (size_t i = 0; i < A->height; i++) {
    printf("| ");
    for (size_t j = 0; j < A->width; j++) {
      printf("%.2f ", A->m[i * A->width + j]);
    }
    printf("|\n");
  }
  printf("\n");
}

void matrix_print_letter(Matrix *A) {
  if (A == NULL)
    errx(EXIT_FAILURE, "Matrix is null");
  for (size_t i = 0; i < A->height; i++) {
    printf("| ");
    for (size_t j = 0; j < A->width; j++) {
      printf("%.2f %c", A->m[i * A->width + j], (char)(i + 'A'));
    }
    printf("|\n");
  }
  printf("\n");
}

// Remplace ta fonction matrix_from_png par celle-ci
Matrix *matrix_from_png(char *file) {
    GError *err = NULL;
    GdkPixbuf *pb_orig = gdk_pixbuf_new_from_file(file, &err);
    if (!pb_orig) errx(1, "Error loading %s", file);

    int w_orig = gdk_pixbuf_get_width(pb_orig);
    int h_orig = gdk_pixbuf_get_height(pb_orig);

    // 1. D'abord on binarise l'image originale (pour garder les traits fins)
    // On le fait manuellement ou via une copie. Ici, logique simple :
    int rowstride = gdk_pixbuf_get_rowstride(pb_orig);
    int n_channels = gdk_pixbuf_get_n_channels(pb_orig);
    guchar *pixels = gdk_pixbuf_get_pixels(pb_orig);

    // On prépare la matrice finale 32x32
    Matrix *ret;
    matrix_init(&ret, 32, 32);
    matrix_zero(ret); // Remplir de 0 (fond)

    // 2. Calcul du ratio pour faire entrer l'image dans 28x28 (marge de 2px)
    // On ne veut pas toucher les bords pour aider la convolution
    float ratio_w = 20.0f / (float)w_orig;
    float ratio_h = 20.0f / (float)h_orig;
    float ratio = (ratio_w < ratio_h) ? ratio_w : ratio_h;

    int new_w = (int)(w_orig * ratio);
    int new_h = (int)(h_orig * ratio);
    
    // Sécurité pour éviter 0
    if (new_w < 1) new_w = 1;
    if (new_h < 1) new_h = 1;

    // 3. Redimensionnement (Scale)
    GdkPixbuf *pb_scaled = gdk_pixbuf_scale_simple(pb_orig, new_w, new_h, GDK_INTERP_BILINEAR);
    
    // 4. Placement au centre (Centering / Padding)
    int offset_x = (32 - new_w) / 2;
    int offset_y = (32 - new_h) / 2;

    guchar *p_scaled = gdk_pixbuf_get_pixels(pb_scaled);
    int rs_scaled = gdk_pixbuf_get_rowstride(pb_scaled);
    int nc_scaled = gdk_pixbuf_get_n_channels(pb_scaled);

    for (int y = 0; y < new_h; y++) {
        for (int x = 0; x < new_w; x++) {
            guchar *p = p_scaled + y * rs_scaled + x * nc_scaled;
            // Moyenne RGB
            double gray = (p[0] + p[1] + p[2]) / 3.0;
            
            // SEUILLAGE ICI : Si c'est sombre, c'est un 1
            // Note: Inverse la logique si ton réseau attend 1 pour encre, 0 pour fond
            if (gray < 180) { 
                ret->m[(y + offset_y) * 32 + (x + offset_x)] = 1.0;
            }
        }
    }

    g_object_unref(pb_orig);
    g_object_unref(pb_scaled);

    ret->height = 32 * 32;
    ret->width = 1;
    return ret;
}
