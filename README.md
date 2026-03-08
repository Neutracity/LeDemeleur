# Le Mistral Gagnant - Word Search Solver

This is a project developed in C to solve word search puzzles from photos. It was built as a school assignment to handle everything from image processing to the final resolution without using external AI libraries.

## Overview

The application takes a photograph of a word search grid, processes the image to identify characters, and highlights the found words.

## Technical parts

- Image processing: The project handles grayscale conversion, deskewing using the Hough transform, and binarization via Sauvola's method. It also includes blob detection to segment the grid and the word list.

- OCR: We implemented a Multi-Layer Perceptron (MLP) from scratch in C. The network was trained on synthetic data to recognize the 26 letters of the alphabet.

- Parallelism: Training and inference are handled using POSIX Threads (Pthread) to speed up computations.

- Interface: The GUI is built with GTK+3 and uses Cairo for drawing the solution lines over the original image.

- Solver: A recursive search algorithm checks all eight directions for each word in the list.

## Build instructions

#### Prerequisites

You need the development headers for GTK 3 and Cairo :

- libgtk-3-dev 
- libcairo2-dev

But you can also use the provided flake.nix if you are on a nixos system:

```
nix develop
```

#### Compilation

Use the provided Makefile to compile the project:

```
cd gui
make
```


#### Running the app

Launch the executable after compilation:

```
./main 
```

## App Overview

![Grettings](preview/image1.png)

![Main View](preview/image2.png)

![Training View](preview/image3.png)

![Manual Testing View](preview/image4.png)
