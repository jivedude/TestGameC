/*
 * GameWorld_world.h
 *
 *  Created on: Aug 31, 2015
 *      Author: jvanbro
 */

#ifndef GAMEWORLD_WORLD_H_
#define GAMEWORLD_WORLD_H_


struct world_position {
	int32 ChunkX;
	int32 ChunkY;
	int32 ChunkZ;

	//Note: Offset from the center of a chunk
	v3 Offset_; // We should create this as a private member with operator for doing the calc of offset
};



struct world_entity_block {
	uint32 EntityCount;
	uint32 LowEntityIndex[16];
	world_entity_block *Next;
};

struct world_chunk {

	int32 ChunkX;
	int32 ChunkY;
	int32 ChunkZ;

	world_entity_block FirstBlock;

	world_chunk *NextChunk;
};

struct world {
	//real32 TileSideInMeters;
	//real32 TileDepthInMeters;
	v3 ChunkDimInMeters;


	//Poormans memory dealloc/alloc
	world_entity_block *FirstFree;

	world_chunk ChunkHash[8192];
};





#endif /* GAMEWORLD_WORLD_H_ */
