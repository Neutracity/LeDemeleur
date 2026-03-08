#include "matrix.h"
#include "network.h"
#include <err.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

// Fonction pour générer deux fichiers : la grille et la liste de mots
void letter_recognition_pipeline(Network *net, const char *grid_file,
                                 const char *words_file) {
  int rows = 0;
  int cols = 0;
  char filepath[256];

  // 1. Détermination de la hauteur (lignes)
  while (1) {
    snprintf(filepath, sizeof(filepath), "letters/grid_letter_%d_0.png",

             rows);
    if (access(filepath, F_OK) != -1)
      rows++;
    else
      break;
  }

  // 2. Détermination de la largeur (colonnes)
  while (1) {
    snprintf(filepath, sizeof(filepath), "letters/grid_letter_0_%d.png",
             cols);
    if (access(filepath, F_OK) != -1)
      cols++;
    else
      break;
  }

  if (rows == 0 || cols == 0) {
    printf("[!] Aucune grille detectee dans le dossier 'letters/'.\n");
    return;
  }

  // --- GÉNÉRATION DU FICHIER GRILLE (grid.txt) ---
  FILE *f_grid = fopen(grid_file, "w");
  if (!f_grid)
    errx(1, "Impossible de creer le fichier de grille : %s", grid_file);

  // Ecriture dimensions: Hauteur Largeur
  fprintf(f_grid, "%d %d\n", rows, cols);
  printf("[info] Traitement de la grille %dx%d...\n", rows, cols);

  for (int i = 0; i < rows; i++) {
    for (int j = 0; j < cols; j++) {
      snprintf(filepath, sizeof(filepath),
               "letters/grid_letter_%d_%d.png", i, j);

      // Si une image manque, on met un placeholder '?'
      if (access(filepath, F_OK) == -1) {
        fputc('?', f_grid);
        continue;
      }

      Matrix *in = matrix_from_png(filepath);
      Matrix *out = network_predict(net, in);
      char c = matrix_restoletter(out);

      // On écrit le caractère dans la grille
      fputc(c, f_grid);

      matrix_free(in);
      matrix_free(out);
    }
    // Retour à la ligne à la fin de chaque rangée
    fputc('\n', f_grid);
  }

  fclose(f_grid);
  printf("[v] Grille sauvegardee dans '%s'\n", grid_file);

  // --- GÉNÉRATION DU FICHIER MOTS (words.txt) ---
  FILE *f_words = fopen(words_file, "w");
  if (!f_words)
    errx(1, "Impossible de creer le fichier de mots : %s", words_file);

  printf("[info] Traitement de la liste de mots...\n");

  int word_idx = 0;
  int words_count = 0;

  // Boucle sur les index de mots (word_0, word_1...)
  while (1) {
    // On vérifie si le mot existe en cherchant sa première lettre (index 0)
    snprintf(filepath, sizeof(filepath), "letters/word_%d_letter_0.png",
             word_idx);

    if (access(filepath, F_OK) == -1) {
      // Si word_X_letter_0 n'existe pas, on suppose qu'il n'y a plus de mots
      break;
    }

    // Boucle sur les lettres du mot courant (letter_0, letter_1...)
    int letter_idx = 0;
    while (1) {
      snprintf(filepath, sizeof(filepath),
               "letters/word_%d_letter_%d.png", word_idx, letter_idx);

      if (access(filepath, F_OK) == -1) {
        // Fin du mot courant
        break;
      }

      Matrix *in = matrix_from_png(filepath);
      Matrix *out = network_predict(net, in);
      char c = matrix_restoletter(out);

      fputc(c, f_words);

      matrix_free(in);
      matrix_free(out);

      letter_idx++;
    }

    // Fin du mot : retour à la ligne
    fputc('\n', f_words);
    words_count++;
    word_idx++;
  }
  fclose(f_words);
  printf("[v] Fichier de mots (vide) sauvegarde dans '%s'\n", words_file);
}
