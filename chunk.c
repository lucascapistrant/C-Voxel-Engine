#include <stdio.h>
#include <limits.h>
#include <string.h>
#include "raylib.h"
#include "chunk.h"
#include "world.h"
#include "perlin.h"

typedef enum {
    FACE_TOP,
    FACE_BOTTOM,
    FACE_LEFT,
    FACE_RIGHT,
    FACE_FRONT,
    FACE_BACK
} FaceDirection;

#define OCTAVE 4
#define SEED 1
#define PERSISTANCE .5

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

static bool AddFaceToMesh(Mesh *mesh, int vertexCapacity, const Vector3 vertices[4], Vector3 normal, Color faceColor) {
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

static bool GenerateFace(Chunk *chunk, int x, int y, int z, FaceDirection face, Color faceColor) {
    Vector3 vertices[4];
    Vector3 normal;
    switch (face) {
        case FACE_TOP:
            normal = (Vector3){0, 1, 0};
            vertices[0] = (Vector3){x - 0.5f, y + 0.5f, z - 0.5f};
            vertices[1] = (Vector3){x - 0.5f, y + 0.5f, z + 0.5f};
            vertices[2] = (Vector3){x + 0.5f, y + 0.5f, z + 0.5f};
            vertices[3] = (Vector3){x + 0.5f, y + 0.5f, z - 0.5f};
            break;
        case FACE_BOTTOM:
            normal = (Vector3){0, -1, 0};
            vertices[0] = (Vector3){x - 0.5f, y - 0.5f, z - 0.5f};
            vertices[1] = (Vector3){x + 0.5f, y - 0.5f, z - 0.5f};
            vertices[2] = (Vector3){x + 0.5f, y - 0.5f, z + 0.5f};
            vertices[3] = (Vector3){x - 0.5f, y - 0.5f, z + 0.5f};
            break;
        case FACE_LEFT:
            normal = (Vector3){-1, 0, 0};
            vertices[0] = (Vector3){x - 0.5f, y - 0.5f, z - 0.5f};
            vertices[1] = (Vector3){x - 0.5f, y - 0.5f, z + 0.5f};
            vertices[2] = (Vector3){x - 0.5f, y + 0.5f, z + 0.5f};
            vertices[3] = (Vector3){x - 0.5f, y + 0.5f, z - 0.5f};
            break;
        case FACE_RIGHT:
            normal = (Vector3){1, 0, 0};
            vertices[0] = (Vector3){x + 0.5f, y - 0.5f, z - 0.5f};
            vertices[1] = (Vector3){x + 0.5f, y + 0.5f, z - 0.5f};
            vertices[2] = (Vector3){x + 0.5f, y + 0.5f, z + 0.5f};
            vertices[3] = (Vector3){x + 0.5f, y - 0.5f, z + 0.5f};
            break;
        case FACE_FRONT:
            normal = (Vector3){0, 0, -1};
            vertices[0] = (Vector3){x - 0.5f, y - 0.5f, z - 0.5f};
            vertices[1] = (Vector3){x - 0.5f, y + 0.5f, z - 0.5f};
            vertices[2] = (Vector3){x + 0.5f, y + 0.5f, z - 0.5f};
            vertices[3] = (Vector3){x + 0.5f, y - 0.5f, z - 0.5f};
            break;
        case FACE_BACK:
            normal = (Vector3){0, 0, 1};
            vertices[0] = (Vector3){x - 0.5f, y - 0.5f, z + 0.5f};
            vertices[1] = (Vector3){x + 0.5f, y - 0.5f, z + 0.5f};
            vertices[2] = (Vector3){x + 0.5f, y + 0.5f, z + 0.5f};
            vertices[3] = (Vector3){x - 0.5f, y + 0.5f, z + 0.5f};
            break;
    }
    return AddFaceToMesh(&chunk->mesh, chunk->meshVertexCapacity, vertices, normal, faceColor);
}

static Chunk *FindLoadedChunk(World *world, int chunkX, int chunkZ) {
    for (int i = 0; i < LOADED_CHUNK_COUNT; i++) {
        for (int j = 0; j < LOADED_CHUNK_COUNT; j++) {
            if(world->chunkLoaded[i][j] &&
                world->chunks[i][j].chunkX == chunkX &&
                world->chunks[i][j].chunkZ == chunkZ
            ) {
                return &world->chunks[i][j];
            }
        }
    }
    return NULL;
}

bool ChunkInit(Chunk *chunk, int chunkX, int chunkZ) {
    chunk->chunkX = chunkX;
    chunk->chunkZ = chunkZ;

    memset(chunk->blocks, 0, sizeof(chunk->blocks));
    // generate a floor at y=1, with a one block drop at the center
    // for (int x = 0; x < CHUNK_SIZE; x++) {
    //     for (int z = 0; z < CHUNK_SIZE; z++) {
    //         if (x == CHUNK_SIZE / 2 && z == CHUNK_SIZE / 2) {
    //             chunk->blocks[x][0][z] = 1; // drop
    //         } else {
    //             chunk->blocks[x][1][z] = 1; // floor
    //         }
    //     }
    // }
    for(int x = 0; x < CHUNK_SIZE; x++) {
        for(int z = 0; z < CHUNK_SIZE; z++) {
            double blockX = (chunkX * CHUNK_SIZE) + x;
            double blockZ = (chunkZ * CHUNK_SIZE) + z;
            double noise = pnoise2d(blockX * 0.03, blockZ * 0.03, PERSISTANCE, OCTAVE, SEED);
            int blockY = (int)((noise + 1) * 0.5 * (CHUNK_SIZE - 1));
            if(blockY > 15) blockY = 15;
            if(blockY < 0) blockY = 0;
            for(int y = blockY; y > 0; y--) {
                chunk->blocks[x][y][z] = 1;
            }
        }
    }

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

bool BuildChunkMesh(World *world, int chunkIndexI, int chunkIndexJ) {
    Chunk *chunk = &world->chunks[chunkIndexI][chunkIndexJ];
    int chunkX = chunk->chunkX;
    int chunkZ = chunk->chunkZ;

    chunk->mesh.vertexCount = 0;
    chunk->mesh.triangleCount = 0;

    for(int x = 0; x < CHUNK_SIZE ; x++) {
        for (int y = 0; y < CHUNK_SIZE ; y++) {
            for(int z = 0; z < CHUNK_SIZE ; z++) {
                if(chunk->blocks[x][y][z] == 1) {
                    // check top face
                    if((y+1) >= CHUNK_SIZE || chunk->blocks[x][y+1][z] == 0) {
                        if(!GenerateFace(chunk, x, y, z, FACE_TOP, (Color){ 180, 230, 150, 255 })) return false;
                    }
                    
                    // check bottom face
                    if((y-1) < 0 || chunk->blocks[x][y-1][z] == 0) {
                        if(!GenerateFace(chunk, x, y, z, FACE_BOTTOM, (Color){ 45, 90, 35, 255 })) return false;
                    }

                    // check left face
                    if((x-1) < 0) {
                        Chunk *nearbyChunk = FindLoadedChunk(world, chunkX - 1, chunkZ);
                        if(!nearbyChunk) {
                            if(!GenerateFace(chunk, x, y, z, FACE_LEFT, (Color){ 120, 180, 90, 255 })) return false;
                        }
                        else if(nearbyChunk->blocks[CHUNK_SIZE - 1][y][z] == 0) {
                            if(!GenerateFace(chunk, x, y, z, FACE_LEFT, (Color){ 120, 180, 90, 255 })) return false;
                        }
                    }
                    else if(chunk->blocks[x-1][y][z] == 0) {
                        if(!GenerateFace(chunk, x, y, z, FACE_LEFT, (Color){ 120, 180, 90, 255 })) return false;
                    }

                    // check right face
                    if((x+1) >= CHUNK_SIZE) {
                        Chunk *nearbyChunk = FindLoadedChunk(world, chunkX + 1, chunkZ);
                        if(!nearbyChunk) {
                            if(!GenerateFace(chunk, x, y, z, FACE_RIGHT, (Color){ 100, 160, 75, 255 })) return false;
                        }
                        else if(nearbyChunk->blocks[0][y][z] == 0) {
                            if(!GenerateFace(chunk, x, y, z, FACE_RIGHT, (Color){ 100, 160, 75, 255 })) return false;
                        }
                    }
                    else if(chunk->blocks[x+1][y][z] == 0) {
                        if(!GenerateFace(chunk, x, y, z, FACE_RIGHT, (Color){ 100, 160, 75, 255 })) return false;
                    }

                    // check front face
                    if((z-1) < 0) {
                        Chunk *nearbyChunk = FindLoadedChunk(world, chunkX, chunkZ - 1);
                        if(!nearbyChunk) {
                            if(!GenerateFace(chunk, x, y, z, FACE_FRONT, (Color){ 80, 140, 60, 255 })) return false;
                        }
                        else if(nearbyChunk->blocks[x][y][CHUNK_SIZE - 1] == 0) {
                            if(!GenerateFace(chunk, x, y, z, FACE_FRONT, (Color){ 80, 140, 60, 255 })) return false;
                        }
                    }
                    else if(chunk->blocks[x][y][z-1] == 0) {
                        if(!GenerateFace(chunk, x, y, z, FACE_FRONT, (Color){ 80, 140, 60, 255 })) return false;
                    }

                    // check back face
                    if((z+1) >= CHUNK_SIZE) {
                        Chunk *nearbyChunk = FindLoadedChunk(world, chunkX, chunkZ + 1);
                        if(!nearbyChunk) {
                            if(!GenerateFace(chunk, x, y, z, FACE_BACK, (Color){ 60, 115, 45, 255 })) return false;
                        }
                        else if(nearbyChunk->blocks[x][y][0] == 0) {
                            if(!GenerateFace(chunk, x, y, z, FACE_BACK, (Color){ 60, 115, 45, 255 })) return false;
                        }
                    }
                    else if(chunk->blocks[x][y][z+1] == 0) {
                        if(!GenerateFace(chunk, x, y, z, FACE_BACK, (Color){ 60, 115, 45, 255 })) return false;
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