#ifndef CHUNK_H
#define CHUNK_H

#include "raylib.h"
#include <stdbool.h>

typedef struct World World;

#define CHUNK_SIZE 16

typedef struct {
    int chunkX;
    int chunkZ;

    int blocks[CHUNK_SIZE][CHUNK_SIZE][CHUNK_SIZE];
    Mesh mesh;
    Model model;
    int meshVertexCapacity;
    bool meshDirty;
} Chunk;

bool ChunkInit(Chunk *chunk, int chunkX, int chunkZ);
bool BuildChunkMesh(World *world, int chunkCoordX, int chunkCoordZ);
void ChunkDraw(Chunk *chunk);
void ChunkUnload(Chunk *chunk);

#endif