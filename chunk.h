#ifndef CHUNK_H
#define CHUNK_H

#include "raylib.h"
#include <stdbool.h>

typedef struct World World;

#define CHUNK_SIZE 16
#define CHUNK_HEIGHT 100
#define OCTAVE 4
#define SEED 1
#define PERSISTANCE .5

typedef struct {
    int chunkX;
    int chunkZ;

    int blocks[CHUNK_SIZE][CHUNK_HEIGHT][CHUNK_SIZE];
    Mesh mesh;
    Model model;
    int meshVertexCapacity;
    bool meshDirty;
} Chunk;

Chunk *FindChunkIndex(World *world, int chunkX, int chunkZ, int *outI, int *outJ);
bool ChunkInit(Chunk *chunk, int chunkX, int chunkZ);
bool BuildChunkMesh(World *world, int chunkCoordX, int chunkCoordZ);
void ChunkDraw(Chunk *chunk);
void ChunkUnload(Chunk *chunk);

#endif