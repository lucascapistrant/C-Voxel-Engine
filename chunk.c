#include <stdio.h>
#include "raylib.h"
#include "chunk.h"

static bool AddFace(Mesh *mesh, Vector3 vertices[6], Vector3 normal, Color faceColor) {

    for(int i = 0; i < 6; i++) {
        int v = mesh->vertexCount + i;
        mesh->vertices[v * 3 + 0] = vertices[i].x;
        mesh->vertices[v * 3 + 1] = vertices[i].y;
        mesh->vertices[v * 3 + 2] = vertices[i].z;

        mesh->normals[v * 3 + 0] = normal.x;
        mesh->normals[v * 3 + 1] = normal.y;
        mesh->normals[v * 3 + 2] = normal.z;

        mesh->colors[v * 4 + 0] = faceColor.r;
        mesh->colors[v * 4 + 1] = faceColor.g;
        mesh->colors[v * 4 + 2] = faceColor.b;
        mesh->colors[v * 4 + 3] = faceColor.a;
    }

    mesh->vertexCount += 6;
    mesh->triangleCount += 2;
    return true;
}

bool ChunkInit(Chunk *chunk, int chunkX, int chunkZ) {
    chunk->chunkX = chunkX;
    chunk->chunkZ = chunkZ;

    // for (int x = 0; x < CHUNK_SIZE; x++) {
    //     for (int y = 0; y < CHUNK_SIZE; y++) {
    //         for (int z = 0; z < CHUNK_SIZE; z++) {
    //             chunk->blocks[x][y][z] = 0;
    //             if (y == 0) {
    //                 chunk->blocks[x][y][z] = 1; // Set the bottom layer of blocks to 1
    //             }
    //         }
    //     }
    // }
    chunk->blocks[0][0][0] = 1;
    chunk->blocks[CHUNK_SIZE - 1][CHUNK_SIZE - 1][CHUNK_SIZE - 1] = 1;

    chunk->mesh = (Mesh){0};
    chunk->model = (Model){0};

    chunk->mesh.vertices = MemAlloc(MAX_VERTICES * 3 * sizeof(float));
    chunk->mesh.normals = MemAlloc(MAX_VERTICES * 3 * sizeof(float));
    chunk->mesh.colors = MemAlloc(MAX_VERTICES * 4 * sizeof(unsigned char));
    
    if(!chunk->mesh.vertices || !chunk->mesh.normals || !chunk->mesh.colors) {
        if(chunk->mesh.vertices != NULL) MemFree(chunk->mesh.vertices);
        if(chunk->mesh.normals != NULL) MemFree(chunk->mesh.normals);
        if(chunk->mesh.colors != NULL) MemFree(chunk->mesh.colors);
        return false;
    }

    chunk->meshDirty = true;
    return true;
}

void BuildChunkMesh(Chunk *chunk) {
    for(int x = 0; x < CHUNK_SIZE ; x++) {
        for (int y = 0; y < CHUNK_SIZE ; y++) {
            for(int z = 0; z < CHUNK_SIZE ; z++) {
                if(chunk->blocks[x][y][z] == 1) {
                    // check top face
                    if((y+1) >= CHUNK_SIZE || chunk->blocks[x][y+1][z] == 0) {
                        Vector3 vertices[6] = {
                            { x - 0.5f, y + 0.5f, z - 0.5f }, // v0
                            { x - 0.5f, y + 0.5f, z + 0.5f }, // v1
                            { x + 0.5f, y + 0.5f, z + 0.5f }, // v2

                            { x - 0.5f, y + 0.5f, z - 0.5f }, // v0
                            { x + 0.5f, y + 0.5f, z + 0.5f }, // v2
                            { x + 0.5f, y + 0.5f, z - 0.5f }  // v3
                        };
                        AddFace(&chunk->mesh, vertices, (Vector3){ 0, 1, 0 }, (Color){ 255, 0, 0, 255 });
                    }
                    
                    // check bottom face
                    if((y-1) < 0 || chunk->blocks[x][y-1][z] == 0) {
                        Vector3 vertices[6] = {
                            { x - 0.5f, y - 0.5f, z - 0.5f }, // v0
                            { x + 0.5f, y - 0.5f, z - 0.5f }, // v1
                            { x + 0.5f, y - 0.5f, z + 0.5f }, // v2

                            { x - 0.5f, y - 0.5f, z - 0.5f }, // v0
                            { x + 0.5f, y - 0.5f, z + 0.5f }, // v2
                            { x - 0.5f, y - 0.5f, z + 0.5f }  // v3
                        };

                        AddFace(&chunk->mesh, vertices, (Vector3){ 0, -1, 0 }, (Color){ 0, 255, 0, 255 });

                    }

                    // check left face
                    if((x-1) < 0 || chunk->blocks[x-1][y][z] == 0) {
                        Vector3 vertices[6] = {
                            { x - 0.5f, y - 0.5f, z - 0.5f }, // v0
                            { x - 0.5f, y - 0.5f, z + 0.5f }, // v1
                            { x - 0.5f, y + 0.5f, z + 0.5f }, // v2

                            { x - 0.5f, y - 0.5f, z - 0.5f }, // v0
                            { x - 0.5f, y + 0.5f, z + 0.5f }, // v2
                            { x - 0.5f, y + 0.5f, z - 0.5f }  // v3
                        };

                        AddFace(&chunk->mesh, vertices, (Vector3){ -1, 0, 0 }, (Color){ 0, 0, 255, 255 });

                    }

                    // check right face
                    if((x+1) >= CHUNK_SIZE || chunk->blocks[x+1][y][z] == 0) {
                        Vector3 vertices[6] = {
                            { x + 0.5f, y - 0.5f, z - 0.5f }, // v0
                            { x + 0.5f, y + 0.5f, z - 0.5f }, // v1
                            { x + 0.5f, y + 0.5f, z + 0.5f }, // v2

                            { x + 0.5f, y - 0.5f, z - 0.5f }, // v0
                            { x + 0.5f, y + 0.5f, z + 0.5f }, // v2
                            { x + 0.5f, y - 0.5f, z + 0.5f }  // v3
                        };

                        AddFace(&chunk->mesh, vertices, (Vector3){ 1, 0, 0 }, (Color){ 255, 255, 0, 255 });

                    }

                    // check front face
                    if((z-1) < 0 || chunk->blocks[x][y][z-1] == 0) {
                        Vector3 vertices[6] = {
                            { x - 0.5f, y - 0.5f, z - 0.5f }, // v0
                            { x - 0.5f, y + 0.5f, z - 0.5f }, // v1
                            { x + 0.5f, y + 0.5f, z - 0.5f }, // v2

                            { x - 0.5f, y - 0.5f, z - 0.5f }, // v0
                            { x + 0.5f, y + 0.5f, z - 0.5f }, // v2
                            { x + 0.5f, y - 0.5f, z - 0.5f }  // v3
                        };

                        AddFace(&chunk->mesh, vertices, (Vector3){ 0, 0, -1 }, (Color){ 255, 0, 255, 255 });

                    }

                    // check back face
                    if((z+1) >= CHUNK_SIZE || chunk->blocks[x][y][z+1] == 0) {
                        Vector3 vertices[6] = {
                            { x - 0.5f, y - 0.5f, z + 0.5f }, // v0
                            { x + 0.5f, y - 0.5f, z + 0.5f }, // v1
                            { x + 0.5f, y + 0.5f, z + 0.5f }, // v2

                            { x - 0.5f, y - 0.5f, z + 0.5f }, // v0
                            { x + 0.5f, y + 0.5f, z + 0.5f }, // v2
                            { x - 0.5f, y + 0.5f, z + 0.5f }  // v3
                        };

                        AddFace(&chunk->mesh, vertices, (Vector3){ 0, 0, 1 }, (Color){ 0, 255, 255, 255 });

                    }
                }
            }
        }
    }

    UploadMesh(&chunk->mesh, false);
    chunk->model = LoadModelFromMesh(chunk->mesh);
}

void ChunkDraw(Chunk *chunk) {
    Vector3 position = {
        chunk->chunkX * CHUNK_SIZE,
        0,
        chunk->chunkZ * CHUNK_SIZE
    };
    DrawModel(chunk->model, position, 1.0f, WHITE);
}

void ChunkUnload(Chunk *chunk) {
    if (chunk == NULL) return;

    if (chunk->model.meshes != NULL) {
        UnloadModel(chunk->model);
    } else {
        if (chunk->mesh.vertices != NULL) MemFree(chunk->mesh.vertices);
        if (chunk->mesh.normals != NULL) MemFree(chunk->mesh.normals);
    }

    chunk->mesh = (Mesh){0};
    chunk->model = (Model){0};
    chunk->meshDirty = false;
}