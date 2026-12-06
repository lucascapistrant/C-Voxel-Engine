#include <stdio.h>
#include "raylib.h"
#include <math.h>
#include "world.h"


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

    World world;

    while (!WindowShouldClose()) {
        UpdateCamera(&camera, CAMERA_FREE);

        WorldUpdate(&world, camera.position);

        BeginDrawing();
        ClearBackground(RAYWHITE);
        BeginMode3D(camera);

        WorldDraw(&world);

        EndMode3D();
        DrawFPS(10, 10);
        EndDrawing();
    }

    WorldUnload(&world);
    CloseWindow();
    return 0;
}