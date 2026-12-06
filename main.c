#include <stdio.h>
#include "raylib.h"
#include "chunk.h"


int main(void) {
    InitWindow(1280, 720, "hello 3d");
    SetTargetFPS(60);

    Camera3D camera = {
        .position   = { 6.0f, 6.0f, 6.0f },
        .target     = { 0.0f, 0.0f, 0.0f },
        .up         = { 0.0f, 1.0f, 0.0f },
        .fovy       = 45.0f,
        .projection = CAMERA_PERSPECTIVE,
    };

    Chunk chunk1;
    Chunk chunk2;

    ChunkInit(&chunk1, 0, 0, 0, RED);
    ChunkInit(&chunk2, 1, 0, 0, BLUE);

    BuildChunkMesh(&chunk1);
    BuildChunkMesh(&chunk2);

    while (!WindowShouldClose()) {
        UpdateCamera(&camera, CAMERA_FREE);

        BeginDrawing();
        ClearBackground(RAYWHITE);
        BeginMode3D(camera);

        ChunkDraw(&chunk1);
        ChunkDraw(&chunk2);

        EndMode3D();
        DrawFPS(10, 10);
        EndDrawing();
    }

    ChunkUnload(&chunk1);
    ChunkUnload(&chunk2);
    CloseWindow();
    return 0;
}