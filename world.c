#include <math.h>
#include <stdio.h>
#include "raylib.h"
#include "world.h"

bool WorldInit(World *world) {
    *world = (World){0};
    return true;
}

bool WorldUpdate(World *world, Vector3 cameraPosition) {
    int cameraChunkX = (int)floorf(cameraPosition.x / CHUNK_SIZE);
    int cameraChunkZ = (int)floorf(cameraPosition.z / CHUNK_SIZE);

    // This simple version rebuilds the whole loaded square when its center changes.
    if (!world->hasCenter ||
        cameraChunkX != world->centerChunkX ||
        cameraChunkZ != world->centerChunkZ
    ) {

        for (int x = 0; x < LOADED_CHUNK_COUNT; x++) {
            for (int z = 0; z < LOADED_CHUNK_COUNT; z++) {
                if (world->loadedChunks[x][z]) {
                    ChunkUnload(&world->chunks[x][z]);
                    world->loadedChunks[x][z] = false;
                }
            }
        }

        world->centerChunkX = cameraChunkX;
        world->centerChunkZ = cameraChunkZ;
        world->hasCenter = true;
    }

    for (int offsetX = -RENDER_DISTANCE;
         offsetX <= RENDER_DISTANCE;
         offsetX++) {
        for (int offsetZ = -RENDER_DISTANCE;
             offsetZ <= RENDER_DISTANCE;
             offsetZ++) {

            int slotX = offsetX + RENDER_DISTANCE;
            int slotZ = offsetZ + RENDER_DISTANCE;

            if (world->loadedChunks[slotX][slotZ]) continue;

            int chunkX = cameraChunkX + offsetX;
            int chunkZ = cameraChunkZ + offsetZ;
            bool differentParity = (chunkX % 2 == 0) != (chunkZ % 2 == 0);
            Color chunkColor = differentParity ? BLUE : RED;

            if (!ChunkInit(&world->chunks[slotX][slotZ], chunkX, chunkZ, chunkColor)) {
                fprintf(stderr, "Failed to initialize chunk (%d, %d)\n", chunkX, chunkZ);
                return false;
            }

            world->loadedChunks[slotX][slotZ] = true;
            BuildChunkMesh(&world->chunks[slotX][slotZ]);
        }
    }

    return true;
}

void WorldDraw(const World *world) {
    for (int x = 0; x < LOADED_CHUNK_COUNT; x++) {
        for (int z = 0; z < LOADED_CHUNK_COUNT; z++) {
            if (world->loadedChunks[x][z]) {
                ChunkDraw((Chunk *)&world->chunks[x][z]);
            }
        }
    }
}

void WorldUnload(World *world) {
    for (int x = 0; x < LOADED_CHUNK_COUNT; x++) {
        for (int z = 0; z < LOADED_CHUNK_COUNT; z++) {
            if (world->loadedChunks[x][z]) {
                ChunkUnload(&world->chunks[x][z]);
                world->loadedChunks[x][z] = false;
            }
        }
    }

    world->hasCenter = false;
}