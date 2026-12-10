#ifndef CHUNK_H
#define CHUNK_H

#include "raylib.h"
#include <stdbool.h>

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
bool BuildChunkMesh(Chunk *chunk);
void ChunkDraw(Chunk *chunk);
void ChunkUnload(Chunk *chunk);

#endif