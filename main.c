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
        // camera movement (will move to separate function, eventually)
        Vector3 movement = {0};
        float step = 20.0f * GetFrameTime();

        if (IsKeyDown(KEY_W)) movement.x += step;
        if (IsKeyDown(KEY_S)) movement.x -= step;
        if (IsKeyDown(KEY_D)) movement.y += step;
        if (IsKeyDown(KEY_A)) movement.y -= step;
        if (IsKeyDown(KEY_SPACE)) movement.z += step;
        if (IsKeyDown(KEY_LEFT_SHIFT)) movement.z -= step;

        Vector2 mouse = GetMouseDelta();
        Vector3 rotation = {
            mouse.x * 0.003f * RAD2DEG,
            mouse.y * 0.003f * RAD2DEG,
            0
        };

        UpdateCameraPro(&camera, movement, rotation, -GetMouseWheelMove());
        // end of camera movement

        if (!WorldUpdate(world, camera.position)) {
            fprintf(stderr, "Failed to update world\n");
            break;
        }

        BeginDrawing();
        ClearBackground((Color){142, 241, 255});
        BeginMode3D(camera);

        WorldDraw(world);

        EndMode3D();
        // show player coordinates and fps
        char playerCoordinates[96];
        snprintf(playerCoordinates, sizeof(playerCoordinates), "X %.2f Y %.2f Z %.2f",
                 camera.position.x, camera.position.y, camera.position.z);
        DrawText(playerCoordinates, 10, 35, 20, BLACK);
        DrawText(TextFormat("%2i FPS", GetFPS()), 10, 10, 20, BLACK);
        EndDrawing();
    }

    WorldUnload(world);
    free(world);
    CloseWindow();
    return 0;
}