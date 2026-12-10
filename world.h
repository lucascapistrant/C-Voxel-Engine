#ifndef WORLD_H
#define WORLD_H

#include "raylib.h"
#include "chunk.h"

#define RENDER_DISTANCE 12
#define LOADED_CHUNK_COUNT (RENDER_DISTANCE * 2 + 1)

typedef struct {
    Chunk chunks[LOADED_CHUNK_COUNT][LOADED_CHUNK_COUNT];
    Vector2 loadedChunks[LOADED_CHUNK_COUNT][LOADED_CHUNK_COUNT];
    bool chunkLoaded[LOADED_CHUNK_COUNT][LOADED_CHUNK_COUNT];
    Vector2 playerChunkCoord;

    int centerChunkX;
    int centerChunkZ;
    bool hasCenter;
} World;

bool WorldInit(World *world);
bool WorldUpdate(World *world, Vector3 cameraPosition);
void WorldDraw(const World *world);
void WorldUnload(World *world);

#endif