#include <stdio.h>
#include <stdlib.h>
#include <time.h>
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

void benchmark_picking() {
    int n = 50000; // Cena pesada com 50 mil primitivas
    int m = 1000;  // 1000 simulacoes de cliques
    
    printf("\n--- BENCHMARK DE SELECAO ESPACIAL (PICKING) ---\n");
    printf("Cena com %d primitivas | Testando %d cliques aleatorios\n", n, m);
    printf("%-22s | %-15s | %-15s | %-12s\n", "Estrategia", "Testes AABB", "Testes Exatos", "Tempo (ms)");
    printf("-----------------------------------------------------------------------\n");

    VectorScene* scene = vector_scene_create(800, 600, (Color){0,0,0});
    srand(42);
    popular_cena(scene, n);
    vector_scene_sort_by_z(scene, true, NULL); // Necessário ordenar antes para o Painter's algorithm
    
    // Gerar coordenadas de pontos de teste
    Point* pontos = malloc(m * sizeof(Point));
    for (int i = 0; i < m; i++) {
        pontos[i] = (Point){(double)(rand() % 800), (double)(rand() % 600)};
    }
    
    // ==========================================
    // Teste Direto (is_opt = false)
    // ==========================================
    PickStats stats_direto;
    unsigned long total_exact_direto = 0;
    clock_t start_direto = clock();
    for (int i = 0; i < m; i++) {
        vector_scene_pick_top_primitive(scene, pontos[i], false, &stats_direto);
        total_exact_direto += stats_direto.exact_tests;
    }
    clock_t end_direto = clock();
    double time_direto = ((double)(end_direto - start_direto)) / CLOCKS_PER_SEC * 1000.0;
    
    printf("%-22s | %-15d | %-15lu | %-12.2f\n", "Direta (Sem AABB)", 0, total_exact_direto, time_direto);
    
    // ==========================================
    // Teste Otimizado (is_opt = true)
    // ==========================================
    PickStats stats_opt;
    unsigned long total_aabb_opt = 0;
    unsigned long total_exact_opt = 0;
    clock_t start_opt = clock();
    for (int i = 0; i < m; i++) {
        vector_scene_pick_top_primitive(scene, pontos[i], true, &stats_opt);
        total_aabb_opt += stats_opt.aabb_tests;
        total_exact_opt += stats_opt.exact_tests;
    }
    clock_t end_opt = clock();
    double time_opt = ((double)(end_opt - start_opt)) / CLOCKS_PER_SEC * 1000.0;
    
    printf("%-22s | %-15lu | %-15lu | %-12.2f\n", "Otimizada (Com AABB)", total_aabb_opt, total_exact_opt, time_opt);
    printf("-----------------------------------------------------------------------\n");

    free(pontos);
    vector_scene_destroy(scene);
}

int main() {
    benchmark_ordenacao();
    benchmark_picking();
    return 0;
}