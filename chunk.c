#include <stdio.h>
#include <limits.h>
#include <string.h>
#include "raylib.h"
#include "chunk.h"

static int CountExposedFaces(const Chunk *chunk) {
    int faceCount = 0;

    for (int x = 0; x < CHUNK_SIZE; x++) {
        for (int y = 0; y < CHUNK_SIZE; y++) {
            for (int z = 0; z < CHUNK_SIZE; z++) {
                if (chunk->blocks[x][y][z] == 0) continue;

                if (y + 1 >= CHUNK_SIZE || chunk->blocks[x][y + 1][z] == 0) faceCount++;
                if (y - 1 < 0 || chunk->blocks[x][y - 1][z] == 0) faceCount++;
                if (x - 1 < 0 || chunk->blocks[x - 1][y][z] == 0) faceCount++;
                if (x + 1 >= CHUNK_SIZE || chunk->blocks[x + 1][y][z] == 0) faceCount++;
                if (z - 1 < 0 || chunk->blocks[x][y][z - 1] == 0) faceCount++;
                if (z + 1 >= CHUNK_SIZE || chunk->blocks[x][y][z + 1] == 0) faceCount++;
            }
        }
    }

    return faceCount;
}

static bool AddFace(Mesh *mesh, int vertexCapacity, const Vector3 vertices[4],
                    Vector3 normal, Color faceColor) {
    if (mesh->vertexCount + 4 > vertexCapacity) return false;

    int baseVertex = mesh->vertexCount;
    for (int i = 0; i < 4; i++) {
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

    int indexOffset = mesh->triangleCount * 3;
    mesh->indices[indexOffset + 0] = (unsigned short)(baseVertex + 0);
    mesh->indices[indexOffset + 1] = (unsigned short)(baseVertex + 1);
    mesh->indices[indexOffset + 2] = (unsigned short)(baseVertex + 2);
    mesh->indices[indexOffset + 3] = (unsigned short)(baseVertex + 0);
    mesh->indices[indexOffset + 4] = (unsigned short)(baseVertex + 2);
    mesh->indices[indexOffset + 5] = (unsigned short)(baseVertex + 3);

    mesh->vertexCount += 4;
    mesh->triangleCount += 2;
    return true;
}

bool ChunkInit(Chunk *chunk, int chunkX, int chunkZ) {
    chunk->chunkX = chunkX;
    chunk->chunkZ = chunkZ;

    memset(chunk->blocks, 0, sizeof(chunk->blocks));
    chunk->blocks[0][0][0] = 1;
    chunk->blocks[CHUNK_SIZE - 1][CHUNK_SIZE - 1][CHUNK_SIZE - 1] = 1;

    chunk->mesh = (Mesh){0};
    chunk->model = (Model){0};

    int faceCount = CountExposedFaces(chunk);
    int vertexCount = faceCount * 4;
    int indexCount = faceCount * 6;
    if (vertexCount > USHRT_MAX + 1) {
        fprintf(stderr, "Chunk mesh exceeds the 16-bit index limit\n");
        return false;
    }

    chunk->meshVertexCapacity = vertexCount;
    if (vertexCount == 0) {
        chunk->meshDirty = true;
        return true;
    }

    chunk->mesh.vertices = MemAlloc((size_t)vertexCount * 3 * sizeof(*chunk->mesh.vertices));
    chunk->mesh.normals = MemAlloc((size_t)vertexCount * 3 * sizeof(*chunk->mesh.normals));
    chunk->mesh.colors = MemAlloc((size_t)vertexCount * 4 * sizeof(*chunk->mesh.colors));
    chunk->mesh.indices = MemAlloc((size_t)indexCount * sizeof(*chunk->mesh.indices));

    if(!chunk->mesh.vertices || !chunk->mesh.normals || !chunk->mesh.colors) {
        if(chunk->mesh.vertices != NULL) MemFree(chunk->mesh.vertices);
        if(chunk->mesh.normals != NULL) MemFree(chunk->mesh.normals);
        if(chunk->mesh.colors != NULL) MemFree(chunk->mesh.colors);
        if(chunk->mesh.indices != NULL) MemFree(chunk->mesh.indices);
        chunk->mesh = (Mesh){0};
        chunk->meshVertexCapacity = 0;
        return false;
    }
    if (chunk->mesh.indices == NULL) {
        MemFree(chunk->mesh.vertices);
        MemFree(chunk->mesh.normals);
        MemFree(chunk->mesh.colors);
        chunk->mesh = (Mesh){0};
        chunk->meshVertexCapacity = 0;
        return false;
    }

    chunk->meshDirty = true;
    return true;
}

bool BuildChunkMesh(Chunk *chunk) {
    chunk->mesh.vertexCount = 0;
    chunk->mesh.triangleCount = 0;

    for(int x = 0; x < CHUNK_SIZE ; x++) {
        for (int y = 0; y < CHUNK_SIZE ; y++) {
            for(int z = 0; z < CHUNK_SIZE ; z++) {
                if(chunk->blocks[x][y][z] == 1) {
                    // check top face
                    if((y+1) >= CHUNK_SIZE || chunk->blocks[x][y+1][z] == 0) {
                        Vector3 vertices[4] = {
                            { x - 0.5f, y + 0.5f, z - 0.5f }, // v0
                            { x - 0.5f, y + 0.5f, z + 0.5f }, // v1
                            { x + 0.5f, y + 0.5f, z + 0.5f }, // v2
                            { x + 0.5f, y + 0.5f, z - 0.5f }  // v3
                        };
                        if (!AddFace(&chunk->mesh, chunk->meshVertexCapacity, vertices,
                                     (Vector3){ 0, 1, 0 }, (Color){ 255, 0, 0, 255 })) return false;
                    }
                    
                    // check bottom face
                    if((y-1) < 0 || chunk->blocks[x][y-1][z] == 0) {
                        Vector3 vertices[4] = {
                            { x - 0.5f, y - 0.5f, z - 0.5f }, // v0
                            { x + 0.5f, y - 0.5f, z - 0.5f }, // v1
                            { x + 0.5f, y - 0.5f, z + 0.5f }, // v2
                            { x - 0.5f, y - 0.5f, z + 0.5f }  // v3
                        };

                        if (!AddFace(&chunk->mesh, chunk->meshVertexCapacity, vertices,
                                     (Vector3){ 0, -1, 0 }, (Color){ 0, 255, 0, 255 })) return false;

                    }

                    // check left face
                    if((x-1) < 0 || chunk->blocks[x-1][y][z] == 0) {
                        Vector3 vertices[4] = {
                            { x - 0.5f, y - 0.5f, z - 0.5f }, // v0
                            { x - 0.5f, y - 0.5f, z + 0.5f }, // v1
                            { x - 0.5f, y + 0.5f, z + 0.5f }, // v2
                            { x - 0.5f, y + 0.5f, z - 0.5f }  // v3
                        };

                        if (!AddFace(&chunk->mesh, chunk->meshVertexCapacity, vertices,
                                     (Vector3){ -1, 0, 0 }, (Color){ 0, 0, 255, 255 })) return false;

                    }

                    // check right face
                    if((x+1) >= CHUNK_SIZE || chunk->blocks[x+1][y][z] == 0) {
                        Vector3 vertices[4] = {
                            { x + 0.5f, y - 0.5f, z - 0.5f }, // v0
                            { x + 0.5f, y + 0.5f, z - 0.5f }, // v1
                            { x + 0.5f, y + 0.5f, z + 0.5f }, // v2
                            { x + 0.5f, y - 0.5f, z + 0.5f }  // v3
                        };

                        if (!AddFace(&chunk->mesh, chunk->meshVertexCapacity, vertices,
                                     (Vector3){ 1, 0, 0 }, (Color){ 255, 255, 0, 255 })) return false;

                    }

                    // check front face
                    if((z-1) < 0 || chunk->blocks[x][y][z-1] == 0) {
                        Vector3 vertices[4] = {
                            { x - 0.5f, y - 0.5f, z - 0.5f }, // v0
                            { x - 0.5f, y + 0.5f, z - 0.5f }, // v1
                            { x + 0.5f, y + 0.5f, z - 0.5f }, // v2
                            { x + 0.5f, y - 0.5f, z - 0.5f }  // v3
                        };

                        if (!AddFace(&chunk->mesh, chunk->meshVertexCapacity, vertices,
                                     (Vector3){ 0, 0, -1 }, (Color){ 255, 0, 255, 255 })) return false;

                    }

                    // check back face
                    if((z+1) >= CHUNK_SIZE || chunk->blocks[x][y][z+1] == 0) {
                        Vector3 vertices[4] = {
                            { x - 0.5f, y - 0.5f, z + 0.5f }, // v0
                            { x + 0.5f, y - 0.5f, z + 0.5f }, // v1
                            { x + 0.5f, y + 0.5f, z + 0.5f }, // v2
                            { x - 0.5f, y + 0.5f, z + 0.5f }  // v3
                        };

                        if (!AddFace(&chunk->mesh, chunk->meshVertexCapacity, vertices,
                                     (Vector3){ 0, 0, 1 }, (Color){ 0, 255, 255, 255 })) return false;

                    }
                }
            }
        }
    }

    if (chunk->mesh.vertexCount == 0) {
        chunk->meshDirty = false;
        return true;
    }

    UploadMesh(&chunk->mesh, false);
    chunk->model = LoadModelFromMesh(chunk->mesh);
    chunk->meshDirty = false;
    return true;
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
        if (chunk->mesh.colors != NULL) MemFree(chunk->mesh.colors);
        if (chunk->mesh.indices != NULL) MemFree(chunk->mesh.indices);
    }

    chunk->mesh = (Mesh){0};
    chunk->model = (Model){0};
    chunk->meshVertexCapacity = 0;
    chunk->meshDirty = false;
}