#include "matrix.h"
#include "network.h"
#include <err.h>
#include <signal.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

// Prototypes des fonctions externes (si elles ne sont pas dans les .h)
void letter_recognition_pipeline(Network *net, const char *grid_file, const char *words_file);
char select_random_file(char *path, char *res, char chat); // Défini dans network.c
void free_full_dataset(); // Défini dans network.c
void network_train_letter(Network *network); // Défini dans network.c

double rng(double x) { return (double)rand(); }

Network *global_network_ptr = NULL;

void handle_sigint(int sig) {
  printf("\n\n [!] Interruption détectée (Ctrl+C) !\n");

  if (global_network_ptr != NULL) {
    printf(" [info] Sauvegarde d'urgence en cours vers 'ocr.net'...\n");
    network_save(global_network_ptr, "ocr.net");
    network_free(global_network_ptr);
    free_full_dataset();
    printf(" [v] Sauvegardé avec succès.\n");
  } else {
    printf(" [x] Rien à sauvegarder.\n");
  }
  exit(0);
}

int main(int argc, char *argv[]) {
  srand(time(NULL));

  signal(SIGINT, handle_sigint);

  Network *network = malloc(sizeof(Network));
  Matrix *in = NULL;
  char r = 0;

  int has_net = 0;
  int run_pipeline = 0;

  for (size_t i = 1; i < argc; i++) {
    if (strcmp(argv[i], "-n") == 0 && i + 1 < argc) {
      network_load(network, argv[i + 1]);
      has_net = 1;
      i++;
    }
    if (strcmp(argv[i], "-t") == 0 && i + 1 < argc) {
      in = matrix_from_png(argv[i + 1]);
      i++;
    }
    if (strcmp(argv[i], "-r") == 0 && i + 1 < argc) {
      r = argv[i + 1][0];
      i++;
    }
    if (strcmp(argv[i], "-p") == 0) {
      run_pipeline = 1;
    }
  }

  if (has_net == 0) {
    network_init(network, 32 * 32, 256, 26, 2);
  }
  global_network_ptr = network;

  if (run_pipeline) {
    letter_recognition_pipeline(network, "grid.txt", "words.txt");
  } else if (r != 0) {
    char res[100];
    char chat;
    chat = select_random_file("./dataset/testing_data", res, r);
    in = matrix_from_png(res);

    Matrix *out = network_predict(network, in);
    printf("Used the image : %s\nExpected result : %c\n", res, chat);
    printf("Neural Network found : %c\n", matrix_restoletter(out));

    matrix_free(in);
    matrix_free(out);
  } else if (in == NULL) {
    size_t iteration = 0;
    while (1) {
      printf("[info] Training iteration : %lu\n", iteration);
      network_train_letter(network);
      iteration++;
    }
  } else {
    Matrix *out = network_predict(network, in);
    printf("Neural Network found : %c\n", matrix_restoletter(out));
    matrix_free(in);
    matrix_free(out);
  }

  network_save(network, "ocr.net");
  network_free(network);
  free_full_dataset();
  
  return 0;
}
