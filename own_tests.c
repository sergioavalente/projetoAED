/**
 * @file own_tests.c
 * @brief Own test cases for the functions not covered by unit_tests.c
 *
 * Algoritmos e Estruturas de Dados 2026/2027
 * Departamento de Electrónica, Telecomunicações e Informática - UA
 * Compile: gcc -Wall -Wextra -Wpedantic -std=c17 -g -O2 -o own_tests \
 *          own_tests.c primitive.c vector_scene.c -lm
 */

#include <stdio.h>
#include <stdlib.h>

#include "primitive.h"
#include "vector_scene.h"

static int g_run = 0;
static int g_failed = 0;

#define CHECK(cond, msg)                                  \
  do {                                                    \
    g_run++;                                              \
    if (!(cond)) {                                        \
      g_failed++;                                         \
      printf("  [FAIL] %s (line %d): %s\n", __func__, __LINE__, msg); \
    }                                                     \
  } while (0)

static const Color WHITE = {255, 255, 255};
static const Color BLACK = {0, 0, 0};

/* Polygon vertices must survive the capacity expansion (4 -> 8 -> 16). */
static void test_polygon_growth(void) {
  Primitive* poly = primitive_create_polygon(1, WHITE, 1.0, 0);
  for (int i = 0; i < 10; i++) {
    CHECK(polygon_add_vertex(poly, (Point){i, 2.0 * i}), "add vertex");
  }
  CHECK(polygon_get_num_vertices(poly) == 10, "10 vertices after growth");
  primitive_destroy(poly);
}

/* Removing an index must shift the following vertices to the left. */
static void test_polygon_remove_shift(void) {
  Primitive* poly = primitive_create_polygon(1, WHITE, 1.0, 0);
  polygon_add_vertex(poly, (Point){0, 0});
  polygon_add_vertex(poly, (Point){10, 0});
  polygon_add_vertex(poly, (Point){10, 10});
  CHECK(polygon_remove_vertex(poly, 0), "remove first vertex");
  CHECK(polygon_get_num_vertices(poly) == 2, "two vertices left");
  BoundingBox box = primitive_get_aabb(poly);
  CHECK(box.min.x == 10.0 && box.max.y == 10.0, "remaining vertices kept");
  primitive_destroy(poly);
}

/* Translation must move the bounding box by the same offset. */
static void test_translate_updates_aabb(void) {
  Primitive* rect = primitive_create_rectangle(1, (Point){0, 0}, 10, 5, WHITE, 1.0, 0);
  primitive_get_aabb(rect);
  primitive_translate(rect, 3.0, -2.0);
  BoundingBox box = primitive_get_aabb(rect);
  CHECK(box.min.x == 3.0 && box.min.y == -2.0, "min moved");
  CHECK(box.max.x == 13.0 && box.max.y == 3.0, "max moved");
  primitive_destroy(rect);
}

/* Scaling a circle by 2 doubles its radius and its bounding box. */
static void test_scale_circle(void) {
  Primitive* c = primitive_create_circle(1, (Point){0, 0}, 5.0, WHITE, 1.0, 0);
  primitive_scale(c, 2.0);
  BoundingBox box = primitive_get_aabb(c);
  CHECK(box.max.x == 10.0 && box.min.x == -10.0, "radius doubled");
  primitive_destroy(c);
}

/* A point on the edge of a segment is inside; a far point is outside. */
static void test_segment_containment(void) {
  Primitive* s = primitive_create_segment(1, (Point){0, 0}, (Point){10, 0}, WHITE, 1.0, 0);
  CHECK(primitive_contains_point(s, (Point){5, 0.5}), "near segment");
  CHECK(!primitive_contains_point(s, (Point){5, 5}), "far from segment");
  primitive_destroy(s);
}

/* Scene must refuse a second primitive with an ID already in use. */
static void test_scene_duplicate_id(void) {
  VectorScene* scene = vector_scene_create(100, 100, BLACK);
  Primitive* a = primitive_create_circle(7, (Point){1, 1}, 1.0, WHITE, 1.0, 0);
  Primitive* b = primitive_create_circle(7, (Point){2, 2}, 1.0, WHITE, 1.0, 0);
  CHECK(vector_scene_add_primitive(scene, a) == 7, "first id accepted");
  CHECK(vector_scene_add_primitive(scene, b) == -1, "duplicate id refused");
  primitive_destroy(b);
  vector_scene_destroy(scene);
}

/* Automatic IDs must be assigned when the primitive has none (id -1). */
static void test_scene_auto_id(void) {
  VectorScene* scene = vector_scene_create(100, 100, BLACK);
  Primitive* a = primitive_create_circle(-1, (Point){1, 1}, 1.0, WHITE, 1.0, 0);
  Primitive* b = primitive_create_circle(-1, (Point){2, 2}, 1.0, WHITE, 1.0, 0);
  int id_a = vector_scene_add_primitive(scene, a);
  int id_b = vector_scene_add_primitive(scene, b);
  CHECK(id_a >= 0 && id_b >= 0 && id_a != id_b, "distinct automatic ids");
  vector_scene_destroy(scene);
}

/* Sorting must order by z_index with both algorithms, and count operations. */
static void test_sort_both_algorithms(void) {
  for (int use_fast = 0; use_fast <= 1; use_fast++) {
    VectorScene* scene = vector_scene_create(100, 100, BLACK);
    int zs[] = {5, 1, 4, 1, 3, 9, 0, 2};
    for (int i = 0; i < 8; i++) {
      vector_scene_add_primitive(
          scene, primitive_create_circle(-1, (Point){i, i}, 1.0, WHITE, 1.0, zs[i]));
    }
    SortStats stats = {0, 0};
    vector_scene_sort_by_z(scene, use_fast, &stats);
    int ordered = 1;
    for (size_t i = 1; i < vector_scene_get_count(scene); i++) {
      if (primitive_get_z_index(vector_scene_get_primitive_by_index(scene, i - 1)) >
          primitive_get_z_index(vector_scene_get_primitive_by_index(scene, i))) {
        ordered = 0;
      }
    }
    CHECK(ordered, "scene ordered by z_index");
    CHECK(stats.comparisons > 0 && stats.swaps > 0, "stats recorded");
    vector_scene_destroy(scene);
  }
}

/* Picking must return the top primitive, and the stats must count the tests. */
static void test_pick_top_and_stats(void) {
  VectorScene* scene = vector_scene_create(100, 100, BLACK);
  vector_scene_add_primitive(scene, primitive_create_rectangle(1, (Point){0, 0}, 50, 50, WHITE, 1.0, 1));
  vector_scene_add_primitive(scene, primitive_create_rectangle(2, (Point){0, 0}, 50, 50, WHITE, 1.0, 9));
  vector_scene_sort_by_z(scene, true, NULL);
  PickStats st = {0, 0};
  Primitive* top = vector_scene_pick_top_primitive(scene, (Point){10, 10}, true, &st);
  CHECK(top != NULL && primitive_get_id(top) == 2, "topmost primitive picked");
  CHECK(st.aabb_tests == 1 && st.exact_tests == 1, "one AABB and one exact test");
  PickStats none = {0, 0};
  CHECK(vector_scene_pick_top_primitive(scene, (Point){90, 90}, true, &none) == NULL,
        "no primitive at empty point");
  vector_scene_destroy(scene);
}

/* Alpha blending: C_final = a*C_new + (1-a)*C_bg, checked on one pixel. */
static void test_render_alpha_blend(void) {
  VectorScene* scene = vector_scene_create(4, 4, BLACK);
  vector_scene_add_primitive(
      scene, primitive_create_rectangle(1, (Point){0, 0}, 4, 4, (Color){200, 0, 0}, 0.5, 0));
  CHECK(vector_scene_render(scene, "own_test_blend.ppm"), "render succeeds");
  FILE* f = fopen("own_test_blend.ppm", "rb");
  CHECK(f != NULL, "output file exists");
  if (f) {
    char magic[3];
    int w, h, maxv;
    unsigned char px[3] = {0, 0, 0};
    if (fscanf(f, "%2s %d %d %d", magic, &w, &h, &maxv) == 4 && fgetc(f) != EOF &&
        fread(px, 1, 3, f) == 3) {
      CHECK(px[0] == 100 && px[1] == 0 && px[2] == 0, "0.5 * 200 over black = 100");
    } else {
      CHECK(0, "PPM header and first pixel readable");
    }
    fclose(f);
  }
  remove("own_test_blend.ppm");
  vector_scene_destroy(scene);
}

/* Save then load must keep polygon vertices (regression for the POLY parser). */
static void test_save_load_polygon(void) {
  VectorScene* scene = vector_scene_create(100, 100, BLACK);
  Primitive* poly = primitive_create_polygon(-1, WHITE, 1.0, 3);
  polygon_add_vertex(poly, (Point){10, 20});
  polygon_add_vertex(poly, (Point){30, 40});
  polygon_add_vertex(poly, (Point){50, 60});
  vector_scene_add_primitive(scene, poly);
  CHECK(vector_scene_save_text(scene, "own_test_scene.vsc"), "save succeeds");
  VectorScene* loaded = vector_scene_load_text("own_test_scene.vsc");
  CHECK(loaded != NULL, "load succeeds");
  if (loaded) {
    Primitive* p = vector_scene_get_primitive_by_index(loaded, 0);
    CHECK(p != NULL && polygon_get_num_vertices(p) == 3, "3 vertices loaded");
    BoundingBox box = primitive_get_aabb(p);
    CHECK(box.min.x == 10.0 && box.min.y == 20.0 && box.max.x == 50.0 && box.max.y == 60.0,
          "vertex coordinates loaded correctly");
    vector_scene_destroy(loaded);
  }
  remove("own_test_scene.vsc");
  vector_scene_destroy(scene);
}


/* Invalid parameters must be refused (NULL), as in the professor's reference. */
static void test_invalid_parameters(void) {
  Color c = {0, 0, 0};
  CHECK(primitive_create_circle(1, (Point){0, 0}, -1.0, c, 1.0, 0) == NULL, "negative radius refused");
  CHECK(primitive_create_circle(1, (Point){0, 0}, 1.0, c, 1.5, 0) == NULL, "alpha above 1 refused");
  CHECK(primitive_create_rectangle(1, (Point){0, 0}, 0, 5, c, 1.0, 0) == NULL, "zero width refused");
  CHECK(primitive_create_polygon(1, c, -0.1, 0) == NULL, "negative alpha refused");
}

/* Getters must cope with NULL without crashing. */
static void test_null_getters(void) {
  CHECK(primitive_get_id(NULL) == -1, "id of NULL");
  CHECK(primitive_get_z_index(NULL) == 0, "z_index of NULL");
  CHECK(vector_scene_get_count(NULL) == 0, "count of NULL scene");
  CHECK(vector_scene_get_primitive_by_id(NULL, 1) == NULL, "lookup in NULL scene");
  primitive_destroy(NULL);
  vector_scene_destroy(NULL);
}

/* Removing a vertex out of range must fail and leave the polygon unchanged. */
static void test_polygon_remove_out_of_range(void) {
  Primitive* poly = primitive_create_polygon(1, (Color){1, 1, 1}, 1.0, 0);
  polygon_add_vertex(poly, (Point){0, 0});
  CHECK(!polygon_remove_vertex(poly, 5), "out-of-range removal refused");
  CHECK(polygon_get_num_vertices(poly) == 1, "polygon unchanged");
  primitive_destroy(poly);
}

/* A rectangle partly outside the canvas must still render only the visible part. */
static void test_render_clipping(void) {
  VectorScene* scene = vector_scene_create(4, 4, (Color){0, 0, 0});
  vector_scene_add_primitive(
      scene, primitive_create_rectangle(1, (Point){-10, -10}, 12, 12, (Color){255, 255, 255}, 1.0, 0));
  CHECK(vector_scene_render(scene, "own_test_clip.ppm"), "render with clipping succeeds");
  FILE* f = fopen("own_test_clip.ppm", "rb");
  if (f) {
    char magic[3];
    int w, h, maxv;
    if (fscanf(f, "%2s %d %d %d", magic, &w, &h, &maxv) == 4) {
      CHECK(w == 4 && h == 4, "canvas size kept");
    }
    fclose(f);
  }
  remove("own_test_clip.ppm");
  vector_scene_destroy(scene);
}

/* Both picking strategies must return the same primitive for the same point. */
static void test_pick_strategies_agree(void) {
  VectorScene* scene = vector_scene_create(200, 200, (Color){0, 0, 0});
  for (int i = 0; i < 30; i++) {
    Point c = {(double)((i * 37) % 200), (double)((i * 53) % 200)};
    vector_scene_add_primitive(
        scene, primitive_create_circle(-1, c, 15.0, (Color){9, 9, 9}, 1.0, (i * 7) % 31));
  }
  vector_scene_sort_by_z(scene, true, NULL);
  int agree = 1;
  for (int x = 0; x < 200; x += 13) {
    for (int y = 0; y < 200; y += 17) {
      Point pt = {(double)x, (double)y};
      Primitive* d = vector_scene_pick_top_primitive(scene, pt, false, NULL);
      Primitive* o = vector_scene_pick_top_primitive(scene, pt, true, NULL);
      if (d != o) agree = 0;
    }
  }
  CHECK(agree, "direct and two-phase picking agree on every sampled point");
  vector_scene_destroy(scene);
}

/* Sorting must keep the insertion order of primitives with equal z_index. */
static void test_sort_stability(void) {
  VectorScene* scene = vector_scene_create(100, 100, (Color){0, 0, 0});
  for (int i = 0; i < 6; i++) {
    vector_scene_add_primitive(
        scene, primitive_create_circle(-1, (Point){i, i}, 1.0, (Color){0, 0, 0}, 1.0, 5));
  }
  vector_scene_sort_by_z(scene, false, NULL);
  int stable = 1;
  for (size_t i = 1; i < vector_scene_get_count(scene); i++) {
    if (primitive_get_id(vector_scene_get_primitive_by_index(scene, i - 1)) >
        primitive_get_id(vector_scene_get_primitive_by_index(scene, i))) {
      stable = 0;
    }
  }
  CHECK(stable, "insertion sort keeps equal keys in order");
  vector_scene_destroy(scene);
}

/* Removing a primitive must shift the rest and keep lookups correct. */
static void test_scene_remove_and_lookup(void) {
  VectorScene* scene = vector_scene_create(100, 100, (Color){0, 0, 0});
  for (int id = 1; id <= 3; id++) {
    vector_scene_add_primitive(
        scene, primitive_create_circle(id, (Point){id, id}, 1.0, (Color){0, 0, 0}, 1.0, 0));
  }
  CHECK(vector_scene_remove_primitive(scene, 2), "remove middle primitive");
  CHECK(vector_scene_get_count(scene) == 2, "two left");
  CHECK(vector_scene_get_primitive_by_id(scene, 2) == NULL, "removed id not found");
  CHECK(vector_scene_get_primitive_by_id(scene, 3) != NULL, "later id still found");
  CHECK(!vector_scene_remove_primitive(scene, 2), "second removal refused");
  vector_scene_destroy(scene);
}

/* Changing the z_index must be visible through the scene. */
static void test_set_z_index(void) {
  VectorScene* scene = vector_scene_create(100, 100, (Color){0, 0, 0});
  vector_scene_add_primitive(
      scene, primitive_create_circle(4, (Point){1, 1}, 1.0, (Color){0, 0, 0}, 1.0, 0));
  CHECK(vector_scene_set_z_index(scene, 4, 42), "set z_index succeeds");
  CHECK(primitive_get_z_index(vector_scene_get_primitive_by_id(scene, 4)) == 42, "z_index changed");
  CHECK(!vector_scene_set_z_index(scene, 99, 1), "unknown id refused");
  vector_scene_destroy(scene);
}

/* Translating a primitive through the scene must move its bounding box. */
static void test_scene_translate(void) {
  VectorScene* scene = vector_scene_create(100, 100, (Color){0, 0, 0});
  vector_scene_add_primitive(
      scene, primitive_create_circle(5, (Point){10, 10}, 2.0, (Color){0, 0, 0}, 1.0, 0));
  CHECK(vector_scene_translate_primitive(scene, 5, 5.0, 0.0), "translate succeeds");
  BoundingBox box = primitive_get_aabb(vector_scene_get_primitive_by_id(scene, 5));
  CHECK(box.min.x == 13.0 && box.max.x == 17.0, "box moved by 5 in x");
  vector_scene_destroy(scene);
}

int main(void) {
  test_polygon_growth();
  test_polygon_remove_shift();
  test_translate_updates_aabb();
  test_scale_circle();
  test_segment_containment();
  test_scene_duplicate_id();
  test_scene_auto_id();
  test_sort_both_algorithms();
  test_pick_top_and_stats();
  test_render_alpha_blend();
  test_save_load_polygon();
  test_invalid_parameters();
  test_null_getters();
  test_polygon_remove_out_of_range();
  test_render_clipping();
  test_pick_strategies_agree();
  test_sort_stability();
  test_scene_remove_and_lookup();
  test_set_z_index();
  test_scene_translate();

  printf("OWN TESTS: %d/%d passed\n", g_run - g_failed, g_run);
  return g_failed == 0 ? 0 : 1;
}
