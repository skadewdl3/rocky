#include <raylib.h>
#include <stdint.h>

void PongOpen(int64_t width, int64_t height, const char* title) {
    InitWindow((int)width, (int)height, title);
    SetTargetFPS(60);
}

int64_t PongMove(int64_t player) {
    int up = player == 1 ? KEY_W : KEY_UP;
    int down = player == 1 ? KEY_S : KEY_DOWN;
    return IsKeyDown(down) - IsKeyDown(up);
}

void PongBeginFrame(void) {
    BeginDrawing();
    ClearBackground(BLACK);
}

void PongDrawBox(int64_t x, int64_t y, int64_t width, int64_t height) {
    DrawRectangle((int)x, (int)y, (int)width, (int)height, RAYWHITE);
}
