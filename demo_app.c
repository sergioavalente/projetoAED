/**
 * @file demo_app.c
 * @brief Application Program Demonstrating VectorScene and Primitive ADTs
 *
 * Algoritmos e Estruturas de Dados (2026/2027)
 * Departamento de Electrónica, Telecomunicações e Informática
 * Universidade de Aveiro
 *
 * This program illustrates the core functionalities of the 2D Vector Engine:
 * 1. Programmatic creation of a 2D vector scene with diverse shapes.
 * 2. Saving the vector scene to a text file (.vsc).
 * 3. Raster rendering of the scene to a PPM image file with alpha blending.
 * 4. Loading a scene from a text file (.vsc).
 * 5. Spatial selection (picking), transformations, z-index updates, and
 * sorting.
 * 6. Saving and rendering the modified scene to new output files.
 */

#include <stdio.h>
#include <stdlib.h>

#include "primitive.h"
#include "primitive_internal.h"
#include "vector_scene.h"

// ============================================================================
// HELPER PRINT FUNCTIONS
// ============================================================================


// ============================================================================
// MAIN APPLICATION
// ============================================================================

int main(void) {
  printf("A carregar a composição artística do grupo...\n");

  // Carrega o ficheiro de texto que criaste
  VectorScene* minha_cena = vector_scene_load_text("art_group_135021_132655.vsc");
  
  if (minha_cena == NULL) {
    fprintf(stderr, "Erro: Não foi possível carregar o ficheiro art_group_135021_132655.vsc\n");
    return EXIT_FAILURE;
  }

  // Renderiza a cena para o ficheiro de imagem PPM
  if (vector_scene_render(minha_cena, "art_group_135021_132655.ppm")) {
    printf("Sucesso! Imagem gerada: 'art_group_135021_132655.ppm'\n");
  } else {
    fprintf(stderr, "Erro ao gerar a imagem PPM.\n");
  }

  // Limpa a memória
  vector_scene_destroy(minha_cena);
  
  return EXIT_SUCCESS;
}