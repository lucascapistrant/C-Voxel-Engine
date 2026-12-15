#include <stdlib.h>
#include <stdio.h>
#include "raylib.h"
#include "world.h"


int main(void) {
    InitWindow(1280, 720, "hello 3d");
    DisableCursor();
    SetTargetFPS(60);

    Camera3D camera = {
        .position   = { 6.0f, 100.0f, 6.0f },
        .target     = { 0.0f, 0.0f, 0.0f },
        .up         = { 0.0f, 1.0f, 0.0f },
        .fovy       = 45.0f,
        .projection = CAMERA_PERSPECTIVE,
    };

    World *world = malloc(sizeof *world);
    if (world == NULL) {
        fprintf(stderr, "Failed to allocate memory for world\n");
        CloseWindow();
        return 1;
    }

    if (!WorldInit(world)) {
        fprintf(stderr, "Failed to initialize world\n");
        free(world);
        CloseWindow();
        return 1;
    }

    while (!WindowShouldClose()) {
        UpdateCamera(&camera, CAMERA_FREE);

        if (!WorldUpdate(world, camera.position)) {
            fprintf(stderr, "Failed to update world\n");
            break;
        }

        BeginDrawing();
        ClearBackground(RAYWHITE);
        BeginMode3D(camera);

        WorldDraw(world);

        EndMode3D();
        DrawFPS(10, 10);
        EndDrawing();
    }

    WorldUnload(world);
    free(world);
    CloseWindow();
    return 0;
}