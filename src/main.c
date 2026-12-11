#include <raylib.h>
#include <raygui.h>

#include <stdio.h>
#include <math.h>

#include "array_list.h"
#include "linked_list.h"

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

void clear_graph() {
    // TODO
}

void circle_graph(const Graph g, float radius) {
    if (al_size(g.adj) == 0) return;
    ArrayListOf(Vector2) ps = g.ps;
    float slices = PI*2/al_size(g.adj);
    float degree = PI/2;

    for (int i = 0; i < al_size(ps); i++) {
        Vector2 *p = al_at(ps, i);
        p->x = cosf(degree)*(float)radius;
        p->y = sinf(degree)*(float)radius;
        degree+=slices;
    }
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
            DrawLine(p1->x, p1->y, p2->x, p2->y, GREEN);
        }
    }

    int f_sz = 6;
    for (int i = 0; i < al_size(g.adj); i++) {
        Vector2 *p = al_at(ps, i);
        DrawCircle((int)p->x, (int)p->y, 10, RED);
        DrawCircleLines((int)p->x, (int)p->y, 10, BLACK);

        char buf[64];
        sprintf(buf, "%d", i);

        float f_wt = MeasureText(buf, f_sz);
        DrawText(buf, p->x-(f_wt/2), p->y-((f_sz/2)+1.f), f_sz, BLACK);
    }

}

bool g_drop_down = false;
int drop_down(Rectangle rec, bool draw) {
    int btnActive = -1;
    if (draw) {
        GuiDropdownBox(rec,
        "Inserir Aresta\n"
        "Mudar Numero de Vertices\n"
        "Novo Grafo", 
        &btnActive, true);
    }

    return btnActive;
}

int graph_resizer(Rectangle rec, bool draw) {
    static int val;
    GuiSpinner(rec, "novo valor", &val, 0, 10, true); 
    printf("%d\n", val);
    return -1;
}

void DrawGui() {
    GuiSetIconScale(2);
    if (GuiButton((Rectangle){ 24, 24, 50, 50 }, "#214#")) 
        g_drop_down = !g_drop_down;
    GuiSetIconScale(1);


    static int sel = 0;
    if (g_drop_down)
    {
        int btnActive = -1;
        GuiDropdownBox((Rectangle){ 24, 74, 300, 40 },
        "Inserir Aresta\n"
        "Mudar Numero de Vertices\n"
        "Novo Grafo", 
        &btnActive, true);

        if (btnActive >= 0) {
            g_drop_down = false, sel = btnActive;
            printf("%d\n", btnActive);
        }
    } else {
        static char buf[100] = {};
        static int val = 0;
        if (sel == 1) {
                GuiSpinner((Rectangle){ 100, 100, 300, 40 }, buf, &val, 0, 10, true); 
                printf("%d\n", val);
        }
        //GuiTextBox((Rectangle){ 100, 100, 300, 40 }, buf, 100, true);
    }
}

int main(void) {
    const int WIDTH = 800, HEIGHT = 500;

    int n, m; scanf("%d %d", &n, &m);

    Graph graph = init_graph(n);

    for (int i = 0; i < m; i++) {
        int a, b; scanf("%d %d", &a, &b);
        ll_push_back(*al_at(graph.adj, a), b);
        ll_push_back(*al_at(graph.adj, b), a);
    }

    InitWindow(WIDTH, HEIGHT, "hello");
    SetTargetFPS(60);
    SetWindowState(FLAG_WINDOW_RESIZABLE);
    GuiSetStyle(DEFAULT, TEXT_SIZE, 20);

    circle_graph(graph, n*n);

    // Drawing
    Camera2D cam = {0};
    cam.target.x = 0, cam.target.y = 0;
    cam.zoom = 1;

    bool menu = 0;
    int dp_state = -1;
    while (!WindowShouldClose()) {
        cam.offset = (Vector2){GetRenderWidth()/2.0f, GetRenderHeight()/2.0f}; 
        cam.zoom = expf(logf(cam.zoom) + ((float)GetMouseWheelMove()*0.1f));
        BeginDrawing();
            BeginMode2D(cam);
                ClearBackground(RED);
                DrawGraph(graph);

            EndMode2D();

        // GUIIII
            GuiSetIconScale(2);
            if (GuiButton((Rectangle){ 24, 24, 50, 50 }, "#214#"))  menu = !menu;
            GuiSetIconScale(1);

            int dp_res = drop_down((Rectangle){ 24, 74, 300, 40 }, menu);
            if (dp_state != -1 || dp_res != -1) {
                menu = 0; // close drop down
                if (dp_res != -1) dp_state = dp_res;

                if (dp_state == 0) {
                    int res = -1; // nova func
                    if (res != -1) dp_state = -1;

                } else if (dp_state == 1) {
                    int res = graph_resizer((Rectangle){ 100, 100, 300, 40 }, true);
                    if (res != -1) dp_state = -1;
                    // mudar o grafo

                }
            }

            // DrawGui();
        EndDrawing();
    }
    return 0;
}
