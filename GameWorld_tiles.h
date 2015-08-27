/*
 * GameWorld_tiles.h
 *
 *  Created on: Aug 17, 2015
 *      Author: jvanbro
 */

#ifndef GAMEWORLD_TILES_H_
#define GAMEWORLD_TILES_H_

#include "GameWorld.h"

struct tile_map_position {
	uint32 AbsTileX;
	uint32 AbsTileY;

	//Note: Offset from the center of a tile
	v2 Offset; // We should create this as a private member with operator for doing the calc of offset
};


struct tile_map_difference {
	v2 dXY;
};

//Location inside a TileChunk
struct tile_chunk_position {
	uint32 TileChunkX;
	uint32 TileChunkY;

	uint32 RelTileX;
	uint32 RelTileY;
};

struct tile_chunk {
	uint32* Tiles;
};

struct tile_map {

	uint32 ChunkShift;
	uint32 ChunkMask;
	uint32 ChunkDim;

	real32 TileSideInMeters;
	int32 TileSideInPixels; //Remove All Pixel references, should be in renderer
	real32 MetersToPixels;

	uint32 TileChunkCountX;
	uint32 TileChunkCountY; //Do we want a Z level.

	tile_chunk *TileChunks;
};



#endif /* GAMEWORLD_TILES_H_ */
