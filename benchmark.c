#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <math.h>
#include "vector_scene.h"
#include "primitive.h"

// Função auxiliar para popular a cena com N objetos aleatórios
void popular_cena(VectorScene* scene, int n) {
    for (int i = 0; i < n; i++) {
        Point center = {(double)(rand() % 800), (double)(rand() % 600)};
        Color c = {rand() % 256, rand() % 256, rand() % 256};
        int z_index = rand() % (n * 10); // Profundidade aleatória
        Primitive* p = primitive_create_circle(-1, center, 15.0 + (rand() % 20), c, 1.0, z_index);
        vector_scene_add_primitive(scene, p);
    }
}

void benchmark_ordenacao() {
    int tamanhos[] = {100, 500, 1000, 5000, 10000, 50000, 100000};
    int num_testes = sizeof(tamanhos) / sizeof(tamanhos[0]);
    
    printf("--- BENCHMARK DE ORDENACAO (Z-INDEX) ---\n");
    printf("%-12s | %-22s | %-12s | %-15s | %-15s\n", "N (Objetos)", "Algoritmo", "Tempo (ms)", "Comparacoes", "Trocas/Moves");
    printf("----------------------------------------------------------------------------------------\n");

    for (int i = 0; i < num_testes; i++) {
        int n = tamanhos[i];
        
        // ==========================================
        // Teste Insertion Sort (use_fast_sort = false)
        // ==========================================
        VectorScene* scene_slow = vector_scene_create(800, 600, (Color){0,0,0});
        srand(42); // Garantir exatamente os mesmos dados gerados em ambas as passagens
        popular_cena(scene_slow, n);
        
        SortStats stats_slow = {0, 0};
        clock_t start_slow = clock();
        vector_scene_sort_by_z(scene_slow, false, &stats_slow);
        clock_t end_slow = clock();
        double time_slow = ((double)(end_slow - start_slow)) / CLOCKS_PER_SEC * 1000.0;
        
        printf("%-12d | %-22s | %-12.2f | %-15lu | %-15lu\n", n, "Insertion Sort O(N^2)", time_slow, stats_slow.comparisons, stats_slow.swaps);
        vector_scene_destroy(scene_slow);
        
        // ==========================================
        // Teste Merge Sort (use_fast_sort = true)
        // ==========================================
        VectorScene* scene_fast = vector_scene_create(800, 600, (Color){0,0,0});
        srand(42); 
        popular_cena(scene_fast, n);
        
        SortStats stats_fast = {0, 0};
        clock_t start_fast = clock();
        vector_scene_sort_by_z(scene_fast, true, &stats_fast);
        clock_t end_fast = clock();
        double time_fast = ((double)(end_fast - start_fast)) / CLOCKS_PER_SEC * 1000.0;
        
        printf("%-12d | %-22s | %-12.2f | %-15lu | %-15lu\n", n, "Merge Sort O(NlogN)", time_fast, stats_fast.comparisons, stats_fast.swaps);
        printf("----------------------------------------------------------------------------------------\n");
        vector_scene_destroy(scene_fast);
    }
}

void popular_poligonos(VectorScene* scene, int n) {
    for (int i = 0; i < n; i++) {
        double cx = (double)(rand() % 800), cy = (double)(rand() % 600);
        Color c = {rand() % 256, rand() % 256, rand() % 256};
        Primitive* p = primitive_create_polygon(-1, c, 1.0, rand() % (n * 10));
        for (int k = 0; k < 20; k++) {
            double ang = 2.0 * 3.14159265358979 * k / 20.0;
            double r = 10.0 + (rand() % 20);
            polygon_add_vertex(p, (Point){cx + r * cos(ang), cy + r * sin(ang)});
        }
        vector_scene_add_primitive(scene, p);
    }
}

void popular_circulos_esquerda(VectorScene* scene, int n) {
    for (int i = 0; i < n; i++) {
        Point center = {(double)(rand() % 400), (double)(rand() % 600)};
        Color c = {rand() % 256, rand() % 256, rand() % 256};
        Primitive* p = primitive_create_circle(-1, center, 15.0 + (rand() % 20), c, 1.0, rand() % (n * 10));
        vector_scene_add_primitive(scene, p);
    }
}

void imprimir_picking(const char* cenario, int n, int m, VectorScene* scene, Point* pontos) {
    PickStats stats_direto = {0, 0};
    clock_t start_direto = clock();
    for (int i = 0; i < m; i++) {
        PickStats s = {0, 0};
        vector_scene_pick_top_primitive(scene, pontos[i], false, &s);
        stats_direto.exact_tests += s.exact_tests;
    }
    clock_t end_direto = clock();
    double time_direto = ((double)(end_direto - start_direto)) / CLOCKS_PER_SEC * 1000.0;

    PickStats stats_opt = {0, 0};
    clock_t start_opt = clock();
    for (int i = 0; i < m; i++) {
        PickStats s = {0, 0};
        vector_scene_pick_top_primitive(scene, pontos[i], true, &s);
        stats_opt.aabb_tests += s.aabb_tests;
        stats_opt.exact_tests += s.exact_tests;
    }
    clock_t end_opt = clock();
    double time_opt = ((double)(end_opt - start_opt)) / CLOCKS_PER_SEC * 1000.0;

    printf("%-12s | %-7d | %-7d | %-14lu | %-14lu | %-14lu | %-14lu | %-9.2f | %-9.2f\n",
           cenario, n, m, stats_direto.exact_tests, stats_opt.aabb_tests,
           stats_opt.exact_tests, stats_direto.exact_tests, time_direto, time_opt);
}

void benchmark_picking() {
    int tamanhos_n[] = {1000, 10000, 50000};
    int m = 1000;

    printf("\n--- BENCHMARK DE SELECAO ESPACIAL (PICKING) ---\n");
    printf("%-12s | %-7s | %-7s | %-14s | %-14s | %-14s | %-14s | %-9s | %-9s\n",
           "Cenario", "N", "M", "Exatos(dir)", "AABB(otim)", "Exatos(otim)", "Exatos(dir)", "t dir ms", "t otim ms");
    printf("---------------------------------------------------------------------------------------------------------------\n");

    for (int a = 0; a < 3; a++) {
        int n = tamanhos_n[a];

        /* Cenario 1: circulos espalhados pelo canvas; cliques aleatorios */
        VectorScene* s1 = vector_scene_create(800, 600, (Color){0,0,0});
        srand(42);
        popular_cena(s1, n);
        vector_scene_sort_by_z(s1, true, NULL);
        Point* p1 = malloc(m * sizeof(Point));
        for (int i = 0; i < m; i++) p1[i] = (Point){(double)(rand() % 800), (double)(rand() % 600)};
        imprimir_picking("Circulos", n, m, s1, p1);
        free(p1); vector_scene_destroy(s1);

        /* Cenario 2: cliques fora de todas as formas (pior caso, zero acertos) */
        VectorScene* s2 = vector_scene_create(800, 600, (Color){0,0,0});
        srand(42);
        popular_circulos_esquerda(s2, n);
        vector_scene_sort_by_z(s2, true, NULL);
        Point* p2 = malloc(m * sizeof(Point));
        for (int i = 0; i < m; i++) p2[i] = (Point){(double)(500 + rand() % 300), (double)(rand() % 600)};
        imprimir_picking("Fora", n, m, s2, p2);
        free(p2); vector_scene_destroy(s2);

        /* Cenario 3: poligonos de 20 vertices (teste exato caro); cliques aleatorios */
        VectorScene* s3 = vector_scene_create(800, 600, (Color){0,0,0});
        srand(42);
        popular_poligonos(s3, n);
        vector_scene_sort_by_z(s3, true, NULL);
        Point* p3 = malloc(m * sizeof(Point));
        for (int i = 0; i < m; i++) p3[i] = (Point){(double)(rand() % 800), (double)(rand() % 600)};
        imprimir_picking("Poligonos20", n, m, s3, p3);
        free(p3); vector_scene_destroy(s3);
        printf("---------------------------------------------------------------------------------------------------------------\n");
    }
}

int main() {
    benchmark_ordenacao();
    benchmark_picking();
    return 0;
}