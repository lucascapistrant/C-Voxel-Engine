#include <math.h>
#include <stdio.h>
#include <string.h>
#include "raylib.h"
#include "world.h"

bool WorldInit(World *world) {
    memset(world, 0, sizeof(World));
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
                world->loadedChunks[x][z] = (Vector2){0};
                world->chunkLoaded[x][z] = false;
            }
        }
    }

    // loop through range, if vector not in loadedChunks, load chunk
    for (int x = minX; x <= maxX; x++) {
        for (int z = minZ; z <= maxZ; z++) {
            bool found = false;
            for (int i = 0; i < LOADED_CHUNK_COUNT; i++) {
                for (int j = 0; j < LOADED_CHUNK_COUNT; j++) {
                    if (world->chunkLoaded[i][j] &&
                        world->loadedChunks[i][j].x == x &&
                        world->loadedChunks[i][j].y == z) {
                        found = true;
                        break;
                    }
                }
                if (found) break;
            }
            if (!found) {
                // find an empty slot in loadedChunks
                bool loaded = false;
                for (int i = 0; i < LOADED_CHUNK_COUNT; i++) {
                    for (int j = 0; j < LOADED_CHUNK_COUNT; j++) {
                        if (!world->chunkLoaded[i][j]) {
                            if (!ChunkInit(&world->chunks[i][j], x, z)) {
                                fprintf(stderr, "Failed to initialize chunk (%d, %d)\n", x, z);
                                return false;
                            }
                            world->loadedChunks[i][j] = (Vector2){x, z};
                            world->chunkLoaded[i][j] = true;
                            if (!BuildChunkMesh(&world->chunks[i][j])) {
                                fprintf(stderr, "Failed to build chunk mesh (%d, %d)\n", x, z);
                                ChunkUnload(&world->chunks[i][j]);
                                world->loadedChunks[i][j] = (Vector2){0};
                                world->chunkLoaded[i][j] = false;
                                return false;
                            }
                            loaded = true;
                            break;
                        }
                    }
                    if (loaded) break;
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
                world->loadedChunks[x][z] = (Vector2){0, 0};
                world->chunkLoaded[x][z] = false;
            }
        }
    }

    world->hasCenter = false;
}