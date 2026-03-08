#include "rcg.h"
#include <gtk/gtk.h>
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char *argv[]) {
  gtk_init(&argc, &argv);

  char *image_path = "picture8.png";
  if (argc > 1) {
    image_path = argv[1];
  }

  printf("Lancement du test OCR sur : %s\n", image_path);

  rcg_pipeline(image_path);

  return 0;
}
