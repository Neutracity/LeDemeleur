#ifndef NETWORK_H
#define NETWORK_H

#include "matrix.h"
#include <stddef.h>

typedef struct {
  size_t n_inputs;
  size_t n_hidden;
  size_t n_hidden_layers;
  size_t n_outputs;
  Matrix **weight;
  Matrix **biases;
} Network;

Network *network_init(Network *n, size_t n_inputs, size_t n_hidden,
                      size_t n_outputs, size_t n_hidden_layers);
void network_save(Network *n, char *file);
void network_load(Network *n, char *file);
void network_print(Network *n);
char select_random_file(char *path, char *res, char chat);

Matrix *network_predict(Network *n, Matrix *inputs);
void network_free(Network *n);
void network_train_letter(Network *network);
void network_train_nxor(Network *network);
void free_full_dataset();

typedef void (*LogCallback)(const char *message);

void network_train_and_save(char *network_path, char *dataset_path,
                            size_t epochs, double rate, LogCallback log_func);

#endif
