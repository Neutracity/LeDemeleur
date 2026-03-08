#ifndef MATRIX_H
#define MATRIX_H

#include <stddef.h>

typedef struct {
  size_t height;
  size_t width;
  double *m;
} Matrix;

Matrix *matrix_init(Matrix **A, size_t height, size_t width);
void matrix_init_he(Matrix *A);
Matrix *matrix_zero(Matrix *A);
Matrix *matrix_rand(Matrix *A);
Matrix *matrix_id(Matrix *A);
Matrix *matrix_applyall(Matrix *A, double (*fptr)(double));
char matrix_restoletter(Matrix *A);
Matrix *matrix_map(Matrix *A, double (*fptr)(double));
Matrix *matrix_byproduct(Matrix *A, Matrix *B);
Matrix *matrix_hardcopy(Matrix *A);
Matrix *matrix_transpose(Matrix *A);
Matrix *matrix_add(Matrix *A, Matrix *B);
void matrix_add_inplace(Matrix *A, Matrix *B);
Matrix *matrix_diff(Matrix *A, Matrix *B);
Matrix *matrix_dotproduct(Matrix *A, Matrix *B);
void matrix_free(Matrix *A);
Matrix *matrix_mult(Matrix *A, double x);
void matrix_print(Matrix *A);
void matrix_print_letter(Matrix *A);
Matrix *matrix_from_png(char *file);

#endif
