#ifndef CHUNK_H
#define CHUNK_H

#include "raylib.h"
#include <stdbool.h>

#define CHUNK_SIZE 16
#define MAX_VERTICES (CHUNK_SIZE * CHUNK_SIZE * CHUNK_SIZE * 6 * 6) // 6 faces, 6 vertices per face

typedef struct {
    int chunkX;
    int chunkY;
    int chunkZ;
    Color color;

    int blocks[CHUNK_SIZE][CHUNK_SIZE][CHUNK_SIZE];
    Mesh mesh;
    Model model;
    bool meshDirty;
} Chunk;

bool ChunkInit(Chunk *chunk, int chunkX, int chunkY, int chunkZ, Color color);
void BuildChunkMesh(Chunk *chunk);
void ChunkDraw(Chunk *chunk);
void ChunkUnload(Chunk *chunk);

#endif