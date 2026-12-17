#include <math.h>
#include <stdio.h>
#include <string.h>
#include "raylib.h"
#include "rlgl.h"
#include "world.h"

static void MarkNeighborsDirty(World *world, int chunkX, int chunkZ) {
    Chunk *lChunk = FindChunkIndex(world, chunkX - 1, chunkZ, NULL, NULL);
    if (lChunk != NULL) lChunk->meshDirty = true;

    Chunk *rChunk = FindChunkIndex(world, chunkX + 1, chunkZ, NULL, NULL);
    if (rChunk != NULL) rChunk->meshDirty = true;

    Chunk *fChunk = FindChunkIndex(world, chunkX, chunkZ + 1, NULL, NULL);
    if (fChunk != NULL) fChunk->meshDirty = true;

    Chunk *bChunk = FindChunkIndex(world, chunkX, chunkZ - 1, NULL, NULL);
    if (bChunk != NULL) bChunk->meshDirty = true;
}

bool WorldInit(World *world) {
    memset(world, 0, sizeof(World));
    world->blockAtlas = LoadTexture("assets/sprite_sheet.png");
    return true;
}

bool WorldUpdate(World *world, Vector3 cameraPosition) {
    int cameraChunkX = (int)floorf(cameraPosition.x / CHUNK_SIZE);
    int cameraChunkZ = (int)floorf(cameraPosition.z / CHUNK_SIZE);

    int minX = cameraChunkX - RENDER_DISTANCE;
    int maxX = cameraChunkX + RENDER_DISTANCE;
    int minZ = cameraChunkZ - RENDER_DISTANCE;
    int maxZ = cameraChunkZ + RENDER_DISTANCE;
    
    // loop through loadedChunks, if vector not in range, unload chunk
    for (int x = 0; x < LOADED_CHUNK_COUNT; x++) {
        for (int z = 0; z < LOADED_CHUNK_COUNT; z++) {
            if (!world->chunkLoaded[x][z]) continue;

            int chunkX = world->chunks[x][z].chunkX;
            int chunkZ = world->chunks[x][z].chunkZ;
            if (chunkX < minX || chunkX > maxX || chunkZ < minZ || chunkZ > maxZ) {
                ChunkUnload(&world->chunks[x][z]);
                world->loadedChunksCoords[x][z] = (Vector2){0};
                world->chunkLoaded[x][z] = false;
                MarkNeighborsDirty(world, chunkX, chunkZ);
            }
        }
    }

    // loop through range, if vector not in loadedChunks, load chunk
    for (int x = minX; x <= maxX; x++) {
        for (int z = minZ; z <= maxZ; z++) {
            bool found = false;
            // loops to find vector
            for (int i = 0; i < LOADED_CHUNK_COUNT; i++) {
                for (int j = 0; j < LOADED_CHUNK_COUNT; j++) {
                    if (world->chunkLoaded[i][j] &&
                        world->loadedChunksCoords[i][j].x == x &&
                        world->loadedChunksCoords[i][j].y == z) {
                        found = true;
                        break;
                    }
                }
                if (found) break;
            }
            if (!found) { // if vector was not in world
                // find an empty slot in loadedChunks
                bool loaded = false;
                for (int i = 0; i < LOADED_CHUNK_COUNT; i++) {
                    for (int j = 0; j < LOADED_CHUNK_COUNT; j++) {
                        if (!world->chunkLoaded[i][j]) {
                            if (!ChunkInit(&world->chunks[i][j], x, z)) { // initialize chunk
                                fprintf(stderr, "Failed to initialize chunk (%d, %d)\n", x, z);
                                return false;
                            }
                            world->loadedChunksCoords[i][j] = (Vector2){x, z};
                            world->chunkLoaded[i][j] = true;
                            MarkNeighborsDirty(world, x, z);
                            loaded = true;
                            break;
                        }
                    }
                    if (loaded) break;
                }
            }
        }
    }
    // second pass, builds dirty meshes
    for(int i = 0; i < LOADED_CHUNK_COUNT; i++) {
        for(int j = 0; j < LOADED_CHUNK_COUNT; j++) {
            if(world->chunkLoaded[i][j] && world->chunks[i][j].meshDirty) {
                if (!BuildChunkMesh(world, i, j)) {
                    Chunk *chunk = &world->chunks[i][j];
                    fprintf(stderr, "Failed to build chunk mesh (%d, %d)\n", chunk->chunkX, chunk->chunkZ);
                    ChunkUnload(chunk);
                    world->loadedChunksCoords[i][j] = (Vector2){0};
                    world->chunkLoaded[i][j] = false;
                    return false;
                }
            }
        }
    }

    return true;
}

void WorldDraw(const World *world) {
    for (int x = 0; x < LOADED_CHUNK_COUNT; x++) {
        for (int z = 0; z < LOADED_CHUNK_COUNT; z++) {
            if (world->chunkLoaded[x][z]) {
                ChunkDraw((Chunk *)&world->chunks[x][z]);
            }
        }
    }
}

void WorldUnload(World *world) {
    for (int x = 0; x < LOADED_CHUNK_COUNT; x++) {
        for (int z = 0; z < LOADED_CHUNK_COUNT; z++) {
            if (world->chunkLoaded[x][z]) {
                ChunkUnload(&world->chunks[x][z]);
                world->loadedChunksCoords[x][z] = (Vector2){0, 0};
                world->chunkLoaded[x][z] = false;
            }
        }
    }
    UnloadTexture(world->blockAtlas);
    world->hasCenter = false;
}