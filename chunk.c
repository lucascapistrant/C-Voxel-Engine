#include <stdio.h>
#include <limits.h>
#include <string.h>
#include "raylib.h"
#include "rlgl.h"
#include "chunk.h"
#include "world.h"
#include "perlin.h"
#include "blocks.h"

typedef enum {
    FACE_TOP,
    FACE_BOTTOM,
    FACE_LEFT,
    FACE_RIGHT,
    FACE_FRONT,
    FACE_BACK
} FaceDirection;

static void GenerateTextureCoords(Vector2 uvs[4], BlockType blocktype) {
    int atlasColumn;
    switch (blocktype) {
        case BLOCK_GRASS:
            atlasColumn = 0;
            break;
        case BLOCK_DIRT:
            atlasColumn = 1;
            break;
        case BLOCK_STONE:
            atlasColumn = 2;
            break;
        case BLOCK_SNOW:
            atlasColumn = 3;
            break;
        case BLOCK_WATER:
            atlasColumn = 4;
            break;
        default:
            atlasColumn = 0;
            break;
    }

    const float tileSize = .1f;
    const float u0 = atlasColumn * tileSize;
    const float u1 = u0 + tileSize;
    const float v0 = 0.0f;
    const float v1 = tileSize;

    uvs[0] = (Vector2){u0, v0};
    uvs[1] = (Vector2){u0, v1};
    uvs[2] = (Vector2){u1, v1};
    uvs[3] = (Vector2){u1, v0};
}

static Color GetFaceTint(FaceDirection face) {
    float brightness;
    switch (face) {
        case FACE_TOP:
            brightness = 1.0f;
            break;
        case FACE_BOTTOM:
            brightness = .4f;
            break;
        case FACE_LEFT:
            brightness = .78f;
            break;
        case FACE_RIGHT:
            brightness = .7f;
            break;
        case FACE_FRONT:
            brightness = .6f;
            break;
        case FACE_BACK:
            brightness = .5f;
            break;
        default:
            return MAGENTA;
    }

    int rgbValue = 255 / brightness;

    return (Color){rgbValue, rgbValue, rgbValue, 255};
}

static int CountExposedFaces(const Chunk *chunk) {
    int faceCount = 0;

    for (int x = 0; x < CHUNK_SIZE; x++) {
        for (int y = 0; y < CHUNK_HEIGHT; y++) {
            for (int z = 0; z < CHUNK_SIZE; z++) {
                if (chunk->blocks[x][y][z] == 0) continue;

                if (y + 1 >= CHUNK_HEIGHT || chunk->blocks[x][y + 1][z] == 0) faceCount++;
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

static bool AddFaceToMesh(Mesh *mesh, int vertexCapacity, const Vector3 vertices[4], const Vector2 texcoords[4], Vector3 normal, Color faceColor) {
    if (mesh->vertexCount + 4 > vertexCapacity) {
        fprintf(stderr, "Overflowed maximum vertex capacity\n");
        return false;
    }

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

        mesh->texcoords[v * 2 + 0] = texcoords[i].x;
        mesh->texcoords[v * 2 + 1] = texcoords[i].y;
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

static bool GenerateFace(Mesh *mesh, int vertexCapacity, int x, int y, int z, FaceDirection face, BlockType blockType) {
    Vector3 vertices[4];
    Vector3 normal;
    Vector2 uvs[4];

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
    GenerateTextureCoords(uvs, blockType);
    return AddFaceToMesh(mesh, vertexCapacity, vertices, uvs, normal, GetFaceTint(face));
}

static void FreeMeshCpuData(Mesh *mesh) {
    if (mesh->vertices != NULL) MemFree(mesh->vertices);
    if (mesh->normals != NULL) MemFree(mesh->normals);
    if (mesh->colors != NULL) MemFree(mesh->colors);
    if (mesh->indices != NULL) MemFree(mesh->indices);
    if (mesh->texcoords != NULL) MemFree(mesh->texcoords);
    mesh->vertices = NULL;
    mesh->normals = NULL;
    mesh->colors = NULL;
    mesh->indices = NULL;
    mesh->texcoords = NULL;
}

static void UnloadMeshResources(Mesh mesh, Model model) {
    if (model.meshes != NULL) {
        UnloadModel(model);
    } else if (mesh.vaoId != 0 || mesh.vboId != NULL) {
        UnloadMesh(mesh);
    } else {
        FreeMeshCpuData(&mesh);
    }
}

Chunk *FindChunkIndex(World *world, int chunkX, int chunkZ, int *outI, int *outJ) {
    for (int i = 0; i < LOADED_CHUNK_COUNT; i++) {
        for (int j = 0; j < LOADED_CHUNK_COUNT; j++) {
            if(world->chunkLoaded[i][j] &&
                world->chunks[i][j].chunkX == chunkX &&
                world->chunks[i][j].chunkZ == chunkZ
            ) {
                if (outI) *outI = i;
                if (outJ) *outJ = j;
                return &world->chunks[i][j];
            }
        }
    }
    return NULL;
}

bool ChunkInit(Chunk *chunk, int chunkX, int chunkZ) {
    chunk->chunkX = chunkX;
    chunk->chunkZ = chunkZ;
    chunk->mesh = (Mesh){0};
    chunk->model = (Model){0};
    chunk->meshVertexCapacity = 0;
    chunk->meshDirty = false;

    memset(chunk->blocks, 0, sizeof(chunk->blocks));
    for(int x = 0; x < CHUNK_SIZE; x++) {
        for(int z = 0; z < CHUNK_SIZE; z++) {
            double blockX = (chunkX * CHUNK_SIZE) + x;
            double blockZ = (chunkZ * CHUNK_SIZE) + z;
            double noise = pnoise2d(blockX * 0.01, blockZ * 0.01, PERSISTANCE, OCTAVE, SEED);
            double normalizedNoise = noise * (1.0 / 1.875);
            int blockY = (int)((normalizedNoise + 1) * 0.5 * (CHUNK_HEIGHT - 1));
            if(blockY > CHUNK_HEIGHT - 1) blockY = CHUNK_HEIGHT - 1;
            if(blockY < 1) blockY = 1;
            if(blockY > 75) chunk->blocks[x][blockY][z] = 4;
            else chunk->blocks[x][blockY][z] = 1;
            for(int y = blockY - 1; y > 0; y--) {
                chunk->blocks[x][y][z] = 3;
            }
            if(blockY < 40) {
                for(int i = 40; i > blockY; i--) {
                    chunk->blocks[x][i][z] = 5;
                }
            }
        }
    }

    chunk->meshDirty = true;
    return true;
}

bool BuildChunkMesh(World *world, int chunkIndexI, int chunkIndexJ) {
    Chunk *chunk = &world->chunks[chunkIndexI][chunkIndexJ];
    if(!chunk->meshDirty) return true; // if the chunk is not dirty, we do not rebuild it.
    int chunkX = chunk->chunkX;
    int chunkZ = chunk->chunkZ;

    int faceCount = CountExposedFaces(chunk);
    int vertexCapacity = faceCount * 4;
    int indexCount = faceCount * 6;
    if (vertexCapacity > USHRT_MAX + 1) {
        fprintf(stderr, "Chunk mesh exceeds the 16-bit index limit\n");
        return false;
    }

    Mesh candidate = {0};
    if (vertexCapacity > 0) {
        candidate.vertices = MemAlloc((size_t)vertexCapacity * 3 * sizeof(*candidate.vertices));
        candidate.normals = MemAlloc((size_t)vertexCapacity * 3 * sizeof(*candidate.normals));
        candidate.colors = MemAlloc((size_t)vertexCapacity * 4 * sizeof(*candidate.colors));
        candidate.indices = MemAlloc((size_t)indexCount * sizeof(*candidate.indices));
        candidate.texcoords = MemAlloc((size_t)vertexCapacity * 2 * sizeof(float));

        if (candidate.vertices == NULL || candidate.normals == NULL ||
            candidate.colors == NULL || candidate.indices == NULL ||
            candidate.texcoords == NULL) {
            FreeMeshCpuData(&candidate);
            return false;
        }
    }

    for(int x = 0; x < CHUNK_SIZE ; x++) {
        for (int y = 0; y < CHUNK_HEIGHT; y++) {
            for(int z = 0; z < CHUNK_SIZE; z++) {
                if(chunk->blocks[x][y][z] != 0) {
                    BlockType blockType = (BlockType)chunk->blocks[x][y][z];

                    // check top face
                    if((y+1) >= CHUNK_HEIGHT || chunk->blocks[x][y+1][z] == 0) {
                        if(!GenerateFace(&candidate, vertexCapacity, x, y, z, FACE_TOP, blockType)) {
                            FreeMeshCpuData(&candidate);
                            return false;
                        }
                    }
                    
                    // check bottom face
                    if((y-1) < 0 || chunk->blocks[x][y-1][z] == 0) {
                        if(!GenerateFace(&candidate, vertexCapacity, x, y, z, FACE_BOTTOM, blockType)) {
                            FreeMeshCpuData(&candidate);
                            return false;
                        }
                    }

                    // check left face
                    if((x-1) < 0) {
                        Chunk *nearbyChunk = FindChunkIndex(world, chunkX - 1, chunkZ, NULL, NULL);
                        if(!nearbyChunk) {
                            if(!GenerateFace(&candidate, vertexCapacity, x, y, z, FACE_LEFT, blockType)) {
                                FreeMeshCpuData(&candidate);
                                return false;
                            }
                        }
                        else if(nearbyChunk->blocks[CHUNK_SIZE - 1][y][z] == 0) {
                            if(!GenerateFace(&candidate, vertexCapacity, x, y, z, FACE_LEFT, blockType)) {
                                FreeMeshCpuData(&candidate);
                                return false;
                            }
                        }
                    }
                    else if(chunk->blocks[x-1][y][z] == 0) {
                        if(!GenerateFace(&candidate, vertexCapacity, x, y, z, FACE_LEFT, blockType)) {
                            FreeMeshCpuData(&candidate);
                            return false;
                        }
                    }

                    // check right face
                    if((x+1) >= CHUNK_SIZE) {
                        Chunk *nearbyChunk = FindChunkIndex(world, chunkX + 1, chunkZ, NULL, NULL);
                        if(!nearbyChunk) {
                            if(!GenerateFace(&candidate, vertexCapacity, x, y, z, FACE_RIGHT, blockType)) {
                                FreeMeshCpuData(&candidate);
                                return false;
                            }
                        }
                        else if(nearbyChunk->blocks[0][y][z] == 0) {
                            if(!GenerateFace(&candidate, vertexCapacity, x, y, z, FACE_RIGHT, blockType)) {
                                FreeMeshCpuData(&candidate);
                                return false;
                            }
                        }
                    }
                    else if(chunk->blocks[x+1][y][z] == 0) {
                        if(!GenerateFace(&candidate, vertexCapacity, x, y, z, FACE_RIGHT, blockType)) {
                            FreeMeshCpuData(&candidate);
                            return false;
                        }
                    }

                    // check front face
                    if((z-1) < 0) {
                        Chunk *nearbyChunk = FindChunkIndex(world, chunkX, chunkZ - 1, NULL, NULL);
                        if(!nearbyChunk) {
                            if(!GenerateFace(&candidate, vertexCapacity, x, y, z, FACE_FRONT, blockType)) {
                                FreeMeshCpuData(&candidate);
                                return false;
                            }
                        }
                        else if(nearbyChunk->blocks[x][y][CHUNK_SIZE - 1] == 0) {
                            if(!GenerateFace(&candidate, vertexCapacity, x, y, z, FACE_FRONT, blockType)) {
                                FreeMeshCpuData(&candidate);
                                return false;
                            }
                        }
                    }
                    else if(chunk->blocks[x][y][z-1] == 0) {
                        if(!GenerateFace(&candidate, vertexCapacity, x, y, z, FACE_FRONT, blockType)) {
                            FreeMeshCpuData(&candidate);
                            return false;
                        }
                    }

                    // check back face
                    if((z+1) >= CHUNK_SIZE) {
                        Chunk *nearbyChunk = FindChunkIndex(world, chunkX, chunkZ + 1, NULL, NULL);
                        if(!nearbyChunk) {
                            if(!GenerateFace(&candidate, vertexCapacity, x, y, z, FACE_BACK, blockType)) {
                                FreeMeshCpuData(&candidate);
                                return false;
                            }
                        }
                        else if(nearbyChunk->blocks[x][y][0] == 0) {
                            if(!GenerateFace(&candidate, vertexCapacity, x, y, z, FACE_BACK, blockType)) {
                                FreeMeshCpuData(&candidate);
                                return false;
                            }
                        }
                    }
                    else if(chunk->blocks[x][y][z+1] == 0) {
                        if(!GenerateFace(&candidate, vertexCapacity, x, y, z, FACE_BACK, blockType)) {
                            FreeMeshCpuData(&candidate);
                            return false;
                        }
                    }
                }
            }
        }
    }

    Model candidateModel = {0};
    if (candidate.vertexCount > 0) {
        UploadMesh(&candidate, false);
        candidateModel = LoadModelFromMesh(candidate);
        if (!IsModelValid(candidateModel)) {
            UnloadMeshResources(candidate, candidateModel);
            return false;
        }

        // bind material to the mesh
        if (candidateModel.materialCount > 0 && candidateModel.materials != NULL) {
            candidateModel.materials[0].maps[MATERIAL_MAP_DIFFUSE].texture = world->blockAtlas;
        }

    } else {
        FreeMeshCpuData(&candidate);
        vertexCapacity = 0;
    }

    Mesh oldMesh = chunk->mesh;
    Model oldModel = chunk->model;
    chunk->mesh = candidate;
    chunk->model = candidateModel;
    chunk->meshVertexCapacity = vertexCapacity;
    chunk->meshDirty = false;
    UnloadMeshResources(oldMesh, oldModel);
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
    UnloadMeshResources(chunk->mesh, chunk->model);

    chunk->mesh = (Mesh){0};
    chunk->model = (Model){0};
    chunk->meshVertexCapacity = 0;
    chunk->meshDirty = false;
}