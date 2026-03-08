#include "network.h"
#include "matrix.h"
#include <dirent.h>
#include <fcntl.h>
#include <math.h>
#include <pthread.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define NUM_THREADS 10

typedef struct {
  Network *n;
  Matrix **inputs;
  Matrix **outputs;
  size_t start_index;
  size_t end_index;
  Matrix **local_dnw;
  Matrix **local_dnb;
} ThreadArgs;

typedef struct {
  Matrix **inputs;
  Matrix **outputs;
  size_t size;
  int loaded;
} FullDataset;

static FullDataset full_data = {0};

size_t count_file(char *path) {
  size_t count = 0;
  DIR *d;
  struct dirent *dir;
  d = opendir(path);
  if (d) {
    while ((dir = readdir(d)) != NULL) {
      if (strcmp(dir->d_name, ".") == 0)
        continue;
      if (strcmp(dir->d_name, "..") == 0)
        continue;
      count++;
    }
    closedir(d);
  }
  return count;
}

Network *network_init(Network *n, size_t n_inputs, size_t n_hidden,
                      size_t n_outputs, size_t n_hidden_layers) {

  n->n_inputs = n_inputs;
  n->n_hidden = n_hidden;
  n->n_outputs = n_outputs;
  n->n_hidden_layers = n_hidden_layers;

  n->weight = malloc((n_hidden_layers + 1) * sizeof(Matrix *));
  n->biases = malloc((n_hidden_layers + 1) * sizeof(Matrix *));

  matrix_init(&n->weight[0], n_hidden, n_inputs);
  matrix_init_he(n->weight[0]);
  for (size_t i = 1; i < n_hidden_layers; i++) {
    matrix_init(&n->weight[i], n_hidden, n_hidden);
    matrix_init_he(n->weight[i]);
  }
  matrix_init(&n->weight[n_hidden_layers], n_outputs, n_hidden);
  matrix_init_he(n->weight[n_hidden_layers]);

  for (size_t i = 0; i < n_hidden_layers; i++) {
    matrix_init(&n->biases[i], n_hidden, 1);
    matrix_zero(n->biases[i]);
  }
  matrix_init(&n->biases[n_hidden_layers], n_outputs, 1);
  matrix_zero(n->biases[n_hidden_layers]);

  return n;
}

void network_save(Network *n, char *file) {
  FILE *f;
  f = fopen(file, "w");
  if (f == NULL) {
    printf("Cant open File\n");
    return;
  }
  fprintf(f, "%lu ", n->n_inputs);
  fprintf(f, "%lu ", n->n_hidden);
  fprintf(f, "%lu ", n->n_hidden_layers);
  fprintf(f, "%lu ", n->n_outputs);

  for (size_t i = 0; i < n->n_hidden_layers + 1; i++) {
    fprintf(f, "%lu ", n->weight[i]->height);
    fprintf(f, "%lu ", n->weight[i]->width);
    for (size_t j = 0; j < n->weight[i]->height * n->weight[i]->width; j++) {
      fprintf(f, "%.15g ", n->weight[i]->m[j]);
    }
  }

  for (size_t i = 0; i < n->n_hidden_layers + 1; i++) {
    fprintf(f, "%lu ", n->biases[i]->height);
    fprintf(f, "%lu ", n->biases[i]->width);
    for (size_t j = 0; j < n->biases[i]->height * n->biases[i]->width; j++) {
      fprintf(f, "%.15g ", n->biases[i]->m[j]);
    }
  }
  fclose(f);
  printf("Network saved to %s\n", file);
}

void network_load(Network *n, char *file) {
  FILE *f;
  f = fopen(file, "r");
  if (f == NULL) {
    printf("Cant open File\n");
    return;
  }
  fscanf(f, "%lu", &n->n_inputs);
  fscanf(f, "%lu ", &n->n_hidden);
  fscanf(f, "%lu ", &n->n_hidden_layers);
  fscanf(f, "%lu ", &n->n_outputs);

  n->weight = malloc((n->n_hidden_layers + 1) * sizeof(Matrix *));
  n->biases = malloc((n->n_hidden_layers + 1) * sizeof(Matrix *));

  for (size_t i = 0; i < n->n_hidden_layers + 1; i++) {
    size_t height;
    size_t width;
    fscanf(f, "%lu ", &height);
    fscanf(f, "%lu ", &width);
    Matrix *m;
    matrix_init(&m, height, width);
    for (size_t j = 0; j < height * width; j++) {
      fscanf(f, "%lf ", &m->m[j]);
    }
    n->weight[i] = m;
  }

  for (size_t i = 0; i < n->n_hidden_layers + 1; i++) {
    size_t height;
    size_t width;
    fscanf(f, "%lu ", &height);
    fscanf(f, "%lu ", &width);
    Matrix *m;
    matrix_init(&m, height, width);
    for (size_t j = 0; j < height * width; j++) {
      fscanf(f, "%lf ", &m->m[j]);
    }
    n->biases[i] = m;
  }
  fclose(f);
  printf("Network loaded from %s\n", file);
}

void network_print(Network *n) {
  printf("-------------------------------------------------\n");
  printf("Nb of inputs: %lu\n", n->n_inputs);
  printf("Nb of hidden per layer: %lu\n", n->n_hidden);
  printf("Nb of layer: %lu\n", n->n_hidden_layers);
  printf("Nb of outputs: %lu\n", n->n_outputs);
  printf("-------------------------------------------------\n");

  printf("Weigth\n");
  for (size_t i = 0; i < n->n_hidden_layers + 1; i++) {
    matrix_print(n->weight[i]);
  }
  printf("Biases\n");
  for (size_t i = 0; i < n->n_hidden_layers + 1; i++) {
    matrix_print(n->biases[i]);
  }
  printf("-------------------------------------------------\n");
}

double sigmoid(double x) { return 1 / (1 + exp(-x)); }
double sigmoid_prime(double x) { return sigmoid(x) * (1 - sigmoid(x)); }
double relu(double x) { return (x <= 0) ? 0 : x; }
double relu_prime(double x) { return (x > 0) ? 1.0 : 0.0; }

Matrix *network_predict(Network *n, Matrix *inputs) {
  Matrix *actual = inputs;
  int is_input = 1;

  for (size_t i = 0; i < n->n_hidden_layers + 1; i++) {
    Matrix *dot = matrix_dotproduct(n->weight[i], actual);
    Matrix *z = matrix_add(dot, n->biases[i]);

    Matrix *next_activation;

    if (i == n->n_hidden_layers) {
      next_activation = matrix_map(z, &sigmoid);
    } else {
      next_activation = matrix_map(z, &relu);
    }

    matrix_free(dot);
    matrix_free(z);

    if (!is_input) {
      matrix_free(actual);
    }
    is_input = 0;
    actual = next_activation;
  }
  return actual;
}

void network_free(Network *n) {
  for (size_t i = 0; i < n->n_hidden_layers + 1; i++) {
    matrix_free(n->weight[i]);
  }
  free(n->weight);
  for (size_t i = 0; i < n->n_hidden_layers + 1; i++) {
    matrix_free(n->biases[i]);
  }
  free(n->biases);
  free(n);
}

void network_backprop(Network *n, Matrix *input, Matrix *output,
                      Matrix **acc_nw, Matrix **acc_nb) {

  Matrix **A = malloc((n->n_hidden_layers + 2) * sizeof(Matrix *));
  Matrix **Z = malloc((n->n_hidden_layers + 1) * sizeof(Matrix *));
  A[0] = input;

  for (size_t i = 0; i < n->n_hidden_layers + 1; i++) {
    Matrix *prod = matrix_dotproduct(n->weight[i], A[i]);
    Z[i] = matrix_add(prod, n->biases[i]);
    matrix_free(prod);

    if (i == n->n_hidden_layers) {
      A[i + 1] = matrix_map(Z[i], &sigmoid);
    } else {
      A[i + 1] = matrix_map(Z[i], &relu);
    }
  }

  Matrix *delta;

  Matrix *diff = matrix_diff(A[n->n_hidden_layers + 1], output);
  Matrix *sig_p = matrix_map(Z[n->n_hidden_layers], &sigmoid_prime);
  delta = matrix_byproduct(diff, sig_p);
  matrix_free(diff);
  matrix_free(sig_p);

  matrix_add_inplace(acc_nb[n->n_hidden_layers], delta);

  Matrix *trans_A_L = matrix_transpose(A[n->n_hidden_layers]);
  Matrix *d_w_temp = matrix_dotproduct(delta, trans_A_L);
  matrix_add_inplace(acc_nw[n->n_hidden_layers], d_w_temp);

  matrix_free(trans_A_L);
  matrix_free(d_w_temp);

  for (int i = n->n_hidden_layers - 1; i >= 0; i--) {
    Matrix *prev_delta = delta;

    Matrix *trans_w = matrix_transpose(n->weight[i + 1]);
    Matrix *dot_prod = matrix_dotproduct(trans_w, prev_delta);
    Matrix *act_prime = matrix_map(Z[i], &relu_prime);

    delta = matrix_byproduct(dot_prod, act_prime);

    matrix_free(trans_w);
    matrix_free(dot_prod);
    matrix_free(act_prime);
    matrix_free(prev_delta);

    matrix_add_inplace(acc_nb[i], delta);

    Matrix *trans_A_i = matrix_transpose(A[i]);
    Matrix *dw_i_temp = matrix_dotproduct(delta, trans_A_i);
    matrix_add_inplace(acc_nw[i], dw_i_temp);

    matrix_free(trans_A_i);
    matrix_free(dw_i_temp);
  }

  matrix_free(delta);

  for (size_t i = 0; i < n->n_hidden_layers + 1; i++) {
    matrix_free(Z[i]);
    matrix_free(A[i + 1]);
  }
  free(A);
  free(Z);
}

void *worker_backprop(void *args) {
  ThreadArgs *t_args = (ThreadArgs *)args;
  Network *n = t_args->n;

  t_args->local_dnw = malloc((n->n_hidden_layers + 1) * sizeof(Matrix *));
  t_args->local_dnb = malloc((n->n_hidden_layers + 1) * sizeof(Matrix *));

  matrix_init(&t_args->local_dnw[0], n->n_hidden, n->n_inputs);
  matrix_zero(t_args->local_dnw[0]);
  for (size_t i = 1; i < n->n_hidden_layers; i++) {
    matrix_init(&t_args->local_dnw[i], n->n_hidden, n->n_hidden);
    matrix_zero(t_args->local_dnw[i]);
  }
  matrix_init(&t_args->local_dnw[n->n_hidden_layers], n->n_outputs,
              n->n_hidden);
  matrix_zero(t_args->local_dnw[n->n_hidden_layers]);

  for (size_t i = 0; i < n->n_hidden_layers; i++) {
    matrix_init(&t_args->local_dnb[i], n->n_hidden, 1);
    matrix_zero(t_args->local_dnb[i]);
  }
  matrix_init(&t_args->local_dnb[n->n_hidden_layers], n->n_outputs, 1);
  matrix_zero(t_args->local_dnb[n->n_hidden_layers]);

  for (size_t i = t_args->start_index; i < t_args->end_index; i++) {
    network_backprop(n, t_args->inputs[i], t_args->outputs[i],
                     t_args->local_dnw, t_args->local_dnb);
  }
  return NULL;
}

void network_mini_batch(Network *n, Matrix **input, Matrix **output,
                        size_t n_test, double rate) {

  int num_threads = NUM_THREADS;
  if (n_test < num_threads)
    num_threads = 1;

  pthread_t threads[num_threads];
  ThreadArgs args[num_threads];

  size_t chunk_size = n_test / num_threads;

  for (int i = 0; i < num_threads; i++) {
    args[i].n = n;
    args[i].inputs = input;
    args[i].outputs = output;
    args[i].start_index = i * chunk_size;
    args[i].end_index = (i == num_threads - 1) ? n_test : (i + 1) * chunk_size;

    pthread_create(&threads[i], NULL, worker_backprop, &args[i]);
  }

  for (int i = 0; i < num_threads; i++) {
    pthread_join(threads[i], NULL);
  }

  for (int i = 1; i < num_threads; i++) {
    for (size_t layer = 0; layer < n->n_hidden_layers + 1; layer++) {
      matrix_add_inplace(args[0].local_dnw[layer], args[i].local_dnw[layer]);
      matrix_add_inplace(args[0].local_dnb[layer], args[i].local_dnb[layer]);

      matrix_free(args[i].local_dnw[layer]);
      matrix_free(args[i].local_dnb[layer]);
    }
    free(args[i].local_dnw);
    free(args[i].local_dnb);
  }

  for (size_t i = 0; i < n->n_hidden_layers + 1; i++) {
    Matrix *scaled_nw = matrix_mult(args[0].local_dnw[i], rate / n_test);
    Matrix *scaled_nb = matrix_mult(args[0].local_dnb[i], rate / n_test);

    Matrix *new_weight = matrix_diff(n->weight[i], scaled_nw);
    Matrix *new_bias = matrix_diff(n->biases[i], scaled_nb);

    matrix_free(n->weight[i]);
    matrix_free(n->biases[i]);
    matrix_free(scaled_nw);
    matrix_free(scaled_nb);
    matrix_free(args[0].local_dnw[i]);
    matrix_free(args[0].local_dnb[i]);

    n->weight[i] = new_weight;
    n->biases[i] = new_bias;
  }

  free(args[0].local_dnw);
  free(args[0].local_dnb);
}

size_t matrix_argmax(Matrix *m) {
  double max_value = m->m[0];
  size_t max_index = 0;
  size_t total_elements = m->height * m->width;

  for (size_t i = 1; i < total_elements; i++) {
    if (m->m[i] > max_value) {
      max_value = m->m[i];
      max_index = i;
    }
  }
  return max_index;
}

void shuffle_data(Matrix **inputs, Matrix **outputs, size_t n) {
  for (size_t i = n - 1; i > 0; i--) {
    size_t j = rand() % (i + 1);
    Matrix *temp_in = inputs[i];
    inputs[i] = inputs[j];
    inputs[j] = temp_in;

    Matrix *temp_out = outputs[i];
    outputs[i] = outputs[j];
    outputs[j] = temp_out;
  }
}

void network_SDG(Network *n, Matrix **train_input, Matrix **train_output,
                 size_t n_train, size_t epochs, size_t batch_size,
                 double rate) {

  Matrix **mini_batch_input = malloc(batch_size * sizeof(Matrix *));
  Matrix **mini_batch_output = malloc(batch_size * sizeof(Matrix *));

  size_t num_batches = n_train / batch_size;
  printf("Starting learning ...\n");

  for (size_t i = 0; i < epochs; i++) {

    if (i > 0 && i % 20 == 0) {
      rate *= 0.9;
    }
    shuffle_data(train_input, train_output, n_train);

    for (size_t k = 0; k < num_batches; k++) {
      for (size_t j = 0; j < batch_size; j++) {
        size_t index = k * batch_size + j;
        mini_batch_input[j] = train_input[index];
        mini_batch_output[j] = train_output[index];
      }
      network_mini_batch(n, mini_batch_input, mini_batch_output, batch_size,
                         rate);
    }

    size_t count = 0;
    for (size_t j = 0; j < n_train; j++) {
      Matrix *prediction = network_predict(n, train_input[j]);
      Matrix *target = train_output[j];

      if (n->n_outputs == 1) {
        int predicted_class = (int)round(prediction->m[0]);
        int target_class = (int)round(target->m[0]);
        if (predicted_class == target_class)
          count++;
      } else {
        if (matrix_argmax(prediction) == matrix_argmax(target))
          count++;
      }
      matrix_free(prediction);
    }
    printf("   == epoch %lu == Accuracy : %lu/%lu\n", i, count, n_train);
  }

  printf("\n");
  free(mini_batch_input);
  free(mini_batch_output);
}

void network_train_nxor(Network *network) {
  size_t n_train = 4;
  size_t batch_size = 4;
  size_t epochs = 50000;
  double rate = 0.20;

  Matrix **in = malloc(n_train * sizeof(Matrix *));
  Matrix **outp = malloc(n_train * sizeof(Matrix *));

  matrix_init(&in[0], 2, 1);
  matrix_init(&outp[0], 1, 1);
  in[0]->m[0] = 0;
  in[0]->m[1] = 0;
  outp[0]->m[0] = 0;

  matrix_init(&in[1], 2, 1);
  matrix_init(&outp[1], 1, 1);
  in[1]->m[0] = 0;
  in[1]->m[1] = 1;
  outp[1]->m[0] = 1;

  matrix_init(&in[2], 2, 1);
  matrix_init(&outp[2], 1, 1);
  in[2]->m[0] = 1;
  in[2]->m[1] = 0;
  outp[2]->m[0] = 1;

  matrix_init(&in[3], 2, 1);
  matrix_init(&outp[3], 1, 1);
  in[3]->m[0] = 1;
  in[3]->m[1] = 1;
  outp[3]->m[0] = 0;

  network_SDG(network, in, outp, n_train, epochs, batch_size, rate);

  network_print(network);
  printf("Showing result of training targeting XOR\n");
  for (size_t i = 0; i < 4; i++) {
    printf("Input : | %f %f | \nResult: ", in[i]->m[0], in[i]->m[1]);
    Matrix *out = network_predict(network, in[i]);
    matrix_print(out);
    matrix_free(out);
  }

  for (size_t i = 0; i < n_train; i++) {
    matrix_free(in[i]);
    matrix_free(outp[i]);
  }
  free(in);
  free(outp);
}

char select_random_file(char *path, char *res, char chat) {
  DIR *d;
  struct dirent *dir;

  char new_path[50] = {0};
  if (chat == 0) {
    chat = 'A' + (rand() % 26);
  }
  sprintf(new_path, "%s/%c", path, chat);
  size_t c = rand() % count_file(new_path);

  char ret[50] = {0};
  d = opendir(new_path);
  if (d) {
    while ((dir = readdir(d)) != NULL) {
      if (strcmp(dir->d_name, ".") == 0)
        continue;
      if (strcmp(dir->d_name, "..") == 0)
        continue;
      if (c == 0) {
        strcat(ret, new_path);
        strcat(ret, "/");
        strcat(ret, dir->d_name);
        break;
      }
      c--;
    }
    closedir(d);
  }
  strcpy(res, ret);
  return chat;
}

void free_full_dataset() {
  if (!full_data.loaded)
    return;
  printf("[Info] Freeing memory...\n");
  for (size_t i = 0; i < full_data.size; i++) {
    matrix_free(full_data.inputs[i]);
    matrix_free(full_data.outputs[i]);
  }
  free(full_data.inputs);
  free(full_data.outputs);
  full_data.loaded = 0;
  full_data.size = 0;
}

void load_entire_dataset(char *root_path) {
  if (full_data.loaded)
    return;

  printf("[Info] Loading ALL images into RAM... (This may take a moment)\n");

  size_t total_files = 0;
  for (int i = 0; i < 26; i++) {
    char dir_path[256];
    sprintf(dir_path, "%s/%c", root_path, 'A' + i);
    total_files += count_file(dir_path);
  }

  printf("[Info] Found %lu images. Allocating memory...\n", total_files);

  full_data.inputs = malloc(total_files * sizeof(Matrix *));
  full_data.outputs = malloc(total_files * sizeof(Matrix *));
  full_data.size = total_files;

  size_t current_idx = 0;
  for (int i = 0; i < 26; i++) {
    char dir_path[256];
    sprintf(dir_path, "%s/%c", root_path, 'A' + i);

    DIR *d = opendir(dir_path);
    struct dirent *dir;

    if (d) {
      while ((dir = readdir(d)) != NULL) {
        if (dir->d_name[0] == '.')
          continue;

        char full_path[512];
        sprintf(full_path, "%s/%s", dir_path, dir->d_name);

        full_data.inputs[current_idx] = matrix_from_png(full_path);

        matrix_init(&full_data.outputs[current_idx], 26, 1);
        matrix_zero(full_data.outputs[current_idx]);
        full_data.outputs[current_idx]->m[i] = 1.0;

        current_idx++;
      }
      closedir(d);
    }
    printf("\r[Info] Loaded class %c...", 'A' + i);
    fflush(stdout);
  }
  full_data.loaded = 1;
  printf("\n[Info] Dataset fully loaded in RAM.\n");
}

void network_train_letter(Network *network) {
  load_entire_dataset("./dataset/small");

  size_t batch_size = 500;
  size_t epochs = 1;
  double rate = 0.05;

  network_SDG(network, full_data.inputs, full_data.outputs, full_data.size,
              epochs, batch_size, rate);
}

void network_SDG_gui(Network *n, Matrix **train_input, Matrix **train_output,
                     size_t n_train, size_t epochs, size_t batch_size,
                     double rate, LogCallback log_func) {

  Matrix **mini_batch_input = malloc(batch_size * sizeof(Matrix *));
  Matrix **mini_batch_output = malloc(batch_size * sizeof(Matrix *));

  size_t num_batches = n_train / batch_size;

  if (log_func)
    log_func("Début de l'entraînement...");

  for (size_t i = 0; i < epochs; i++) {
    char buffer[256];

    if (i > 0 && i % 20 == 0) {
      rate *= 0.9;
      if (log_func) {
        sprintf(buffer, "Adjustment du taux d'apprentissage : %.4f", rate);
        log_func(buffer);
      }
    }

    shuffle_data(train_input, train_output, n_train);

    for (size_t k = 0; k < num_batches; k++) {
      for (size_t j = 0; j < batch_size; j++) {
        size_t index = k * batch_size + j;
        mini_batch_input[j] = train_input[index];
        mini_batch_output[j] = train_output[index];
      }
      network_mini_batch(n, mini_batch_input, mini_batch_output, batch_size,
                         rate);
    }

    size_t count = 0;
    for (size_t j = 0; j < n_train; j++) {
      Matrix *prediction = network_predict(n, train_input[j]);
      Matrix *target = train_output[j];

      if (matrix_argmax(prediction) == matrix_argmax(target))
        count++;
      matrix_free(prediction);
    }

    if (log_func) {
      sprintf(buffer, "Epoch %lu/%lu - Précision : %lu/%lu (%.2f%%)", i + 1,
              epochs, count, n_train, ((double)count / n_train) * 100.0);
      log_func(buffer);
    }
  }

  free(mini_batch_input);
  free(mini_batch_output);
}

void network_train_and_save(char *network_path, char *dataset_path,
                            size_t epochs, double rate, LogCallback log_func) {

  Network *temp_network = malloc(sizeof(Network));

  FILE *f = fopen(network_path, "r");
  if (f) {
    fclose(f);
    if (log_func)
      log_func("Chargement du réseau existant...");
    network_load(temp_network, network_path);
  } else {
    if (log_func)
      log_func("Création d'un nouveau réseau...");
    network_init(temp_network, 32 * 32, 256, 26, 2);
  }

  if (log_func)
    log_func("Chargement des données (cela peut prendre du temps)...");

  free_full_dataset();
  load_entire_dataset(dataset_path);

  if (full_data.size == 0) {
    if (log_func)
      log_func("Erreur : Aucune donnée trouvée dans le dossier !");
    network_free(temp_network);
    return;
  }

  size_t batch_size = 300;
  network_SDG_gui(temp_network, full_data.inputs, full_data.outputs,
                  full_data.size, epochs, batch_size, rate, log_func);

  if (log_func)
    log_func("Sauvegarde du réseau...");
  network_save(temp_network, network_path);

  if (log_func)
    log_func("Entraînement terminé avec succès !");

  network_free(temp_network);
}
