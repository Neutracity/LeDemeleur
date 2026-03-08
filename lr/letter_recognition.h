#ifndef  LETTER_RECOGNITION_H
#define LETTER_RECOGNITION_H
#include "network.h"

void letter_recognition_pipeline(Network *net, const char *grid_file, const char *words_file);

#endif
