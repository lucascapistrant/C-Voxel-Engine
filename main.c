#include <stdio.h>
#include "raylib.h"

#define WORLD_WIDTH 10
#define WORLD_HEIGHT 10
#define WORLD_DEPTH 10

#define MAX_QUADS (WORLD_WIDTH * WORLD_HEIGHT * WORLD_DEPTH * 6)
#define MAX_VERTICES (MAX_QUADS * 4)

int world[WORLD_WIDTH][WORLD_HEIGHT][WORLD_DEPTH] = {0};

Mesh mesh = {0};

void InitializeWorld() {
    static const char *smiley[WORLD_HEIGHT] = {
        "....##....",
        "..######..",
        ".########.",
        "##########",
        "##..##..##",
        "##..##..##",
        "##########",
        "###....###",
        ".##....##.",
        "..######.."
    };

    for (int row = 0; row < WORLD_HEIGHT; row++) {
        int y = WORLD_HEIGHT - 1 - row;
        for (int x = 0; x < WORLD_WIDTH; x++) {
            if (smiley[row][x] == '#') {
                world[x][y][WORLD_DEPTH / 2] = 1;
            }
        }
    }
}

static bool AddFace(Mesh *mesh, Vector3 vertices[6], Vector3 normal) {
    if (mesh->vertexCount + 6 > MAX_VERTICES) return false;

    for(int i = 0; i < 6; i++) {
        int v = mesh->vertexCount + i;
        mesh->vertices[v * 3 + 0] = vertices[i].x;
        mesh->vertices[v * 3 + 1] = vertices[i].y;
        mesh->vertices[v * 3 + 2] = vertices[i].z;

        mesh->normals[v * 3 + 0] = normal.x;
        mesh->normals[v * 3 + 1] = normal.y;
        mesh->normals[v * 3 + 2] = normal.z;
    }

    mesh->vertexCount += 6;
    mesh->triangleCount += 2;
    return true;
}

void BuildChunkMesh() {
    for(int x = 0; x < WORLD_WIDTH; x++) {
        for (int y = 0; y < WORLD_HEIGHT; y++) {
            for(int z = 0; z < WORLD_DEPTH; z++) {

                if(world[x][y][z] == 1) {
                    DrawCube((Vector3){x, y, z}, 1, 1, 1, GRAY);
                    // check top face
                    if((y+1) >= WORLD_HEIGHT || world[x][y+1][z] == 0) {
                        Vector3 vertices[6] = {
                            { x - 0.5f, y + 0.5f, z - 0.5f }, // v0
                            { x - 0.5f, y + 0.5f, z + 0.5f }, // v1
                            { x + 0.5f, y + 0.5f, z + 0.5f }, // v2

                            { x - 0.5f, y + 0.5f, z - 0.5f }, // v0
                            { x + 0.5f, y + 0.5f, z + 0.5f }, // v2
                            { x + 0.5f, y + 0.5f, z - 0.5f }  // v3
                        };

                        AddFace(&mesh, vertices, (Vector3){ 0, 1, 0 });
                    }
                    
                    // check bottom face
                    if((y-1) < 0 || world[x][y-1][z] == 0) {
                        Vector3 vertices[6] = {
                            { x - 0.5f, y - 0.5f, z - 0.5f }, // v0
                            { x + 0.5f, y - 0.5f, z - 0.5f }, // v1
                            { x + 0.5f, y - 0.5f, z + 0.5f }, // v2

                            { x - 0.5f, y - 0.5f, z - 0.5f }, // v0
                            { x + 0.5f, y - 0.5f, z + 0.5f }, // v2
                            { x - 0.5f, y - 0.5f, z + 0.5f }  // v3
                        };

                        AddFace(&mesh, vertices, (Vector3){ 0, -1, 0 });

                    }

                    // check left face
                    if((x-1) < 0 || world[x-1][y][z] == 0) {
                        Vector3 vertices[6] = {
                            { x - 0.5f, y - 0.5f, z - 0.5f }, // v0
                            { x - 0.5f, y - 0.5f, z + 0.5f }, // v1
                            { x - 0.5f, y + 0.5f, z + 0.5f }, // v2

                            { x - 0.5f, y - 0.5f, z - 0.5f }, // v0
                            { x - 0.5f, y + 0.5f, z + 0.5f }, // v2
                            { x - 0.5f, y + 0.5f, z - 0.5f }  // v3
                        };

                        AddFace(&mesh, vertices, (Vector3){ -1, 0, 0 });

                    }

                    // check right face
                    if((x+1) >= WORLD_WIDTH || world[x+1][y][z] == 0) {
                        Vector3 vertices[6] = {
                            { x + 0.5f, y - 0.5f, z - 0.5f }, // v0
                            { x + 0.5f, y + 0.5f, z - 0.5f }, // v1
                            { x + 0.5f, y + 0.5f, z + 0.5f }, // v2

                            { x + 0.5f, y - 0.5f, z - 0.5f }, // v0
                            { x + 0.5f, y + 0.5f, z + 0.5f }, // v2
                            { x + 0.5f, y - 0.5f, z + 0.5f }  // v3
                        };

                        AddFace(&mesh, vertices, (Vector3){ 1, 0, 0 });

                    }

                    // check front face
                    if((z-1) < 0 || world[x][y][z-1] == 0) {
                        Vector3 vertices[6] = {
                            { x - 0.5f, y - 0.5f, z - 0.5f }, // v0
                            { x - 0.5f, y + 0.5f, z - 0.5f }, // v1
                            { x + 0.5f, y + 0.5f, z - 0.5f }, // v2

                            { x - 0.5f, y - 0.5f, z - 0.5f }, // v0
                            { x + 0.5f, y + 0.5f, z - 0.5f }, // v2
                            { x + 0.5f, y - 0.5f, z - 0.5f }  // v3
                        };

                        AddFace(&mesh, vertices, (Vector3){ 0, 0, -1 });

                    }

                    // check back face
                    if((z+1) >= WORLD_DEPTH || world[x][y][z+1] == 0) {
                        Vector3 vertices[6] = {
                            { x - 0.5f, y - 0.5f, z + 0.5f }, // v0
                            { x + 0.5f, y - 0.5f, z + 0.5f }, // v1
                            { x + 0.5f, y + 0.5f, z + 0.5f }, // v2

                            { x - 0.5f, y - 0.5f, z + 0.5f }, // v0
                            { x + 0.5f, y + 0.5f, z + 0.5f }, // v2
                            { x - 0.5f, y + 0.5f, z + 0.5f }  // v3
                        };

                        AddFace(&mesh, vertices, (Vector3){ 0, 0, 1 });

                    }
                }
            }
        }
    }

    UploadMesh(&mesh, false);
}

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

    mesh.vertices = MemAlloc(MAX_VERTICES * 3 * sizeof(float));
    mesh.normals = MemAlloc(MAX_VERTICES * 3 * sizeof(float));

    InitializeWorld();
    BuildChunkMesh();
    Model model = LoadModelFromMesh(mesh);
    Vector3 position = { 0.0f, 0.0f, 0.0f };

    while (!WindowShouldClose()) {
        UpdateCamera(&camera, CAMERA_FREE);

        BeginDrawing();
        ClearBackground(RAYWHITE);
        BeginMode3D(camera);

        DrawModel(model, position, 1.0f, RED);

        DrawGrid(10, 1.0f);

        EndMode3D();
        DrawFPS(10, 10);
        EndDrawing();
    }
    CloseWindow();
    return 0;
}