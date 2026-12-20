#include <raylib.h>
#include <raygui.h>

#include <stdio.h>
#include <math.h>
#include <stdlib.h>

#include "array_list.h"
#include "stack.h"
#include "linked_list.h"
#include <time.h>

typedef struct {
    ArrayListOf(LinkedListOf(int)) adj;
    ArrayListOf(Vector2) ps;
} Graph;

Graph init_graph(int n) {
    Graph graph;
    graph.ps  = al_init(n, Vector2);
    graph.adj = al_init(n, LinkedListOf(int));
    for (int i = 0; i < n; i++)
        *al_at(graph.adj, i) = ll_init(int);

    return graph;
}

void clear_graph(Graph* g) {
    al_clear(g->ps);
    for (int i = 0; i < al_size(g->adj); i++)
        ll_clear(*al_at(g->adj, i));
    al_clear(g->adj);
}

void circle_graph(const Graph g, float radius) {
    if (al_size(g.adj) == 0) return;
    ArrayListOf(Vector2) ps = g.ps;
    float slices = PI*2/al_size(g.adj);
    float degree = PI/2;

    int* ps_i = malloc(al_size(ps)*sizeof(int));
    for (int i = 0; i < al_size(ps); i++) ps_i[i] = i;
    for (int i = 0; i < al_size(ps); i++) {
        int j = (rand()%(al_size(ps)-i))+i;
        int tmp = ps_i[i];
        ps_i[i] = ps_i[j];
        ps_i[j] = tmp;
    }

    for (int i = 0; i < al_size(ps); i++) {
        Vector2 *p = al_at(ps, ps_i[i]);
        p->x = cosf(degree)*(float)radius;
        p->y = sinf(degree)*(float)radius;
        degree+=slices;
    }
    free(ps_i);
}

void spring_layout(const Graph g, float ideal_len) {
    int n = al_size(g.adj);
    if (n <= 1) return;

    int span = fminf(n * n, 150);
    if (span < 100) span = 100;
    for (int i = 0; i < n; i++) {
        Vector2 *p = al_at(g.ps, i);
        p->x = (float)((rand() % (span * 2 + 1)) - span);
        p->y = (float)((rand() % (span * 2 + 1)) - span);
    }

    Vector2 *disp_acc = calloc((size_t)n, sizeof(Vector2));
    if (!disp_acc) return;

    const int steps = 1000;
    const float k_repel = 18000.0f;
    const float k_spring = 0.08f;
    const float k_gravity = 0.05f;

    for (int iter = 0; iter < steps; iter++) {
        for (int i = 0; i < n; i++) {
            disp_acc[i].x = 0.0f;
            disp_acc[i].y = 0.0f;
        }

        // Repulsion
        for (int i = 0; i < n; i++) {
            Vector2 *pi = al_at(g.ps, i);
            for (int j = i + 1; j < n; j++) {
                Vector2 *pj = al_at(g.ps, j);
                float dx = pi->x - pj->x;
                float dy = pi->y - pj->y;
                float dist2 = dx * dx + dy * dy + 0.01f;
                float dist = sqrtf(dist2);
                float f = k_repel / dist2;
                float fx = (dx / dist) * f;
                float fy = (dy / dist) * f;

                disp_acc[i].x += fx;
                disp_acc[i].y += fy;
                disp_acc[j].x -= fx;
                disp_acc[j].y -= fy;
            }
        }

        // Spring attraction
        for (int i = 0; i < n; i++) {
            Vector2 *pi = al_at(g.ps, i);
            LinkedListOf(int) v = *al_at(g.adj, i);
            for (LinkedListIt(int) it = ll_head(v); it != ll_end(v); it = ll_next(it)) {
                int j = *ll_at(it);
                if (j <= i) continue;
                Vector2 *pj = al_at(g.ps, j);
                float dx = pj->x - pi->x;
                float dy = pj->y - pi->y;
                float dist = sqrtf(dx * dx + dy * dy) + 0.001f;
                float f = k_spring * (dist - ideal_len);
                float fx = (dx / dist) * f;
                float fy = (dy / dist) * f;

                disp_acc[i].x += fx;
                disp_acc[i].y += fy;
                disp_acc[j].x -= fx;
                disp_acc[j].y -= fy;
            }
        }

        // center pull
        for (int i = 0; i < n; i++) {
            Vector2 *pi = al_at(g.ps, i);
            disp_acc[i].x -= pi->x * k_gravity;
            disp_acc[i].y -= pi->y * k_gravity;
        }

        float t = (float)iter / (float)(steps - 1);
        float max_step = 30.0f * (1.0f - t) + 0.3f;

        for (int i = 0; i < n; i++) {
            Vector2 *pi = al_at(g.ps, i);
            float dx = disp_acc[i].x;
            float dy = disp_acc[i].y;
            float mag = sqrtf(dx * dx + dy * dy);
            if (mag > 0.0001f) {
                float move = fminf(mag, max_step);
                pi->x += (dx / mag) * move;
                pi->y += (dy / mag) * move;
            }
        }
    }

    free(disp_acc);
}

int reload(char* file_name, Graph* g) {


    //todo check correctness of the file
    FILE* file = fopen(file_name, "r");
    if (file == NULL) {
        perror("Cannot open file");
        return -1;
    }

    int err;
    int n, m; err = fscanf(file, "%d %d", &n, &m);
    if (err == -1 || n > 100 || m > 10000) return -1;

    Graph graph = init_graph(n);

    for (int i = 0; i < m; i++) {
        int a, b; err = fscanf(file, "%d %d", &a, &b);
        if (a >= n || b >= n || err == -1) {
            clear_graph(&graph);
            return -1;
        }

        ll_push_back(*al_at(graph.adj, a), b);
        ll_push_back(*al_at(graph.adj, b), a);
    }

    clear_graph(g);
    *g = graph;
    circle_graph(*g, fminf(150, fmaxf(n*n, 10)));
    return 0;
}

void DrawGraph(const Graph g) {
    if (al_size(g.adj) == 0) return;
    ArrayListOf(Vector2) ps = g.ps;

    for (int i = 0; i < al_size(g.adj); i++) {
        LinkedListOf(int) v = *al_at(g.adj, i);
        LinkedListIt(int) it = ll_head(v);
        for (; it != ll_end(v); it = ll_next(it)) {
            Vector2 *p1 = al_at(ps, i);
            Vector2 *p2 = al_at(ps, *ll_at(it));
            DrawLine(p1->x, p1->y, p2->x, p2->y, WHITE);
        }
    }

    int f_sz = 6;
    for (int i = 0; i < al_size(g.adj); i++) {
        Vector2 *p = al_at(ps, i);
        DrawCircle((int)p->x, (int)p->y, 10, (Color){ 20, 20, 20, 255 });
        DrawCircleLinesEx(*p, 10, 1.3, WHITE);

        char buf[64];
        sprintf(buf, "%d", i);

        float f_wt = MeasureText(buf, f_sz);
        DrawText(buf, p->x-(f_wt/2), p->y-((f_sz/2)+1.f), f_sz, WHITE);
    }
}

bool g_drop_down = false;
int drop_down(Rectangle rec, bool draw) {
    int btnActive = -1;
    if (draw) {
        GuiDropdownBox(rec,
        "Reload\n"
        "Sim Layout\n"
        "Circle Layout",
        &btnActive, true);
    }

    return btnActive;
}

void camera_interaction(Camera2D *cam) {
    cam->zoom = expf(logf(cam->zoom) + ((float)GetMouseWheelMove()*0.1f));

    // move
    if (IsMouseButtonDown(MOUSE_BUTTON_RIGHT)) {
        Vector2 delta = GetMouseDelta();
        cam->offset.x += delta.x;
        cam->offset.y += delta.y;
    }
}

int main(void) {
    srand((unsigned int)time(NULL));
    const int WIDTH = 800, HEIGHT = 500;

    Graph graph = init_graph(0);
    reload(".in", &graph);

    InitWindow(WIDTH, HEIGHT, "hello");
    SetTargetFPS(60);
    SetWindowState(FLAG_WINDOW_RESIZABLE);
    GuiSetStyle(DEFAULT, TEXT_SIZE, 20);

    // Drawing
    Camera2D cam = {0};
    cam.target.x = 0, cam.target.y = 0;
    cam.zoom = 1;
    cam.offset = (Vector2){GetRenderWidth()/2.0f, GetRenderHeight()/2.0f}; 

    bool menu = 0;
    int dp_state = -1;

    while (!WindowShouldClose()) {
        camera_interaction(&cam);

        BeginDrawing();
            BeginMode2D(cam);
                ClearBackground(BLACK);
                DrawGraph(graph);

            EndMode2D();

        // GUIIII
            GuiSetIconScale(2);
            if (GuiButton((Rectangle){ 24, 24, 50, 50 }, "#214#"))  menu = !menu;
            GuiSetIconScale(1);

            int dp_res = drop_down((Rectangle){ 24, 74, 300, 40 }, menu);
            if (dp_state != -1 || dp_res != -1) {
                if (dp_res != -1) dp_state = dp_res;

                if (dp_state == 0) {
                    static int res = 0;
                    if (res == 1) WaitTime(0.125), res = 0;
                    else if (reload(".in", &graph) == -1) ClearBackground(RED), res = 1;

                    if (res == 0) dp_state = -1;

                } else if (dp_state == 1) {
                    spring_layout(graph, fmaxf(al_size(graph.adj), 20));
                    dp_state = -1;
                } else if (dp_state == 2) {
                    circle_graph(graph, fminf(150, fmaxf(al_size(graph.adj)*al_size(graph.adj), 10)));
                    dp_state = -1;
                }

                if (dp_state == -1) menu = 0;
            }

        EndDrawing();
    }
    return 0;
}
