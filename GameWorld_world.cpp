/*
 * GameWorld_world.cpp
 *
 *  Created on: Aug 31, 2015
 *      Author: jvanbro
 */

#include "GameWorld.h"
#include "GameWorld_world.h"
#include <stdio.h>

#define TILES_PER_CHUNK 16
#define TILE_CHUNK_UNINITIALIZED INT32_MAX

inline world_position NullPosition() {
	world_position Result = { };
	Result.ChunkX = TILE_CHUNK_UNINITIALIZED;
	return Result;
}

inline bool32 IsValid(world_position P) {
	bool32 Result = (P.ChunkX != TILE_CHUNK_UNINITIALIZED);
	return Result;
}

inline bool32 IsCanonical(real32 ChunkDim, real32 TileRel) {
	// TODO(casey): Fix floating point math so this can be exact?
	real32 Epsilon = 0.1f;
	bool32 Result = ((TileRel >= (-0.5f*ChunkDim - Epsilon)) &&
			(TileRel <= (0.5f*ChunkDim + Epsilon)));

	return (Result);
}

inline bool32 IsCanonical(world *World, v3 Offset) {
	bool32 Result = (IsCanonical(World->ChunkDimInMeters.X, Offset.X) && IsCanonical(World->ChunkDimInMeters.Y, Offset.Y)
						&& (IsCanonical(World->ChunkDimInMeters.X,Offset.Z)));

	return (Result);
}

internal v3 Subtract(world *World, world_position *A, world_position *B) {

	v3 dTile = { (real32) A->ChunkX - (real32) B->ChunkX, (real32) A->ChunkY - (real32) B->ChunkY , (real32) A->ChunkZ - (real32) B->ChunkZ };

	v3 Result = Hadamard(World->ChunkDimInMeters , dTile) + (A->Offset_ - B->Offset_);

	return Result;

}

inline bool32 AreInSameChunk(world *World, world_position *A, world_position *B) {
	Assert(IsCanonical(World, A->Offset_));
	Assert(IsCanonical(World, B->Offset_));

	bool32 Result = ((A->ChunkX == B->ChunkX) && (A->ChunkY == B->ChunkY) && (A->ChunkZ == B->ChunkZ));

	return (Result);
}

inline world_chunk *
GetWorldChunk(world *World, int32 ChunkX, int32 ChunkY, int32 ChunkZ, memory_arena *Arena = 0) {
	uint32 HashValue = 19 * ChunkX + 7 * ChunkY;
	uint32 HashSlot = HashValue & (ArrayCount(World->ChunkHash) - 1);

	world_chunk *Chunk = World->ChunkHash + HashSlot;

	do {
		if ((ChunkX == Chunk->ChunkX) && (ChunkY == Chunk->ChunkY) && (ChunkZ == Chunk->ChunkZ)) {

			break;
		}

		if (Arena && (Chunk->ChunkX != 0) && (!Chunk->NextChunk)) {
			//make a next chunk
			Chunk->NextChunk = PushStruct(Arena, world_chunk);
			Chunk = Chunk->NextChunk;
			Chunk->ChunkX = 0;
		}
		if (Arena && (Chunk->ChunkX == 0)) {
			//initialize this chunk

			Chunk->ChunkX = ChunkX;
			Chunk->ChunkY = ChunkY;
			Chunk->ChunkZ = ChunkZ;
			Chunk->NextChunk = 0;

			break;
		}

		Chunk = Chunk->NextChunk;

	} while (Chunk);

	return Chunk;

}

internal void InitializeWorld(world *World, real32 TileSideInMeters) {

	World->TileSideInMeters = TileSideInMeters;
	World->ChunkDimInMeters = {(real32)TILES_PER_CHUNK * TileSideInMeters,
								(real32)TILES_PER_CHUNK * TileSideInMeters,
								(real32) TileSideInMeters};
	World->TileDepthInMeters = (real32) TileSideInMeters;

	/*for(uint32 WorldChunkIndex = 0;
	 WorldChunkIndex < ArrayCount(World->WorldChunkHash);
	 ++WorldChunkIndex)
	 {
	 World->WorldChunkHash[WorldChunkIndex].ChunkX = TILE_CHUNK_UNINITIALIZED;
	 }*/
}

inline void RecanonicalizeCoord(real32 ChunkDim, int32 *Tile, real32 *TileRel) {
	int32 Offset = RoundReal32ToInt32(*TileRel / ChunkDim); //round pushes about half over
	*Tile += Offset;
	*TileRel -= Offset * ChunkDim; //TODO: Watch out for rounding errors!!

	Assert(IsCanonical(ChunkDim,*TileRel));

}

inline world_position MapIntoChunkSpace(world *World, world_position BasePos, v3 Offset) {
	world_position Result = BasePos;

	Result.Offset_ += Offset;
	RecanonicalizeCoord(World->ChunkDimInMeters.X, &Result.ChunkX, &Result.Offset_.X);
	RecanonicalizeCoord(World->ChunkDimInMeters.Y, &Result.ChunkY, &Result.Offset_.Y);
	RecanonicalizeCoord(World->ChunkDimInMeters.Z, &Result.ChunkZ, &Result.Offset_.Z);

	return (Result);
}

inline world_position ChunkPositionFromTilePosition(world *World, int32 AbsTileX, int32 AbsTileY, int32 AbsTileZ) {


	/*Result.ChunkX = AbsTileX / TILES_PER_CHUNK;
	Result.ChunkY = AbsTileY / TILES_PER_CHUNK;
	Result.ChunkZ = AbsTileZ / TILES_PER_CHUNK;*/

	world_position BasePos = {};
	v3 Offset = World->TileSideInMeters *V3((real32)AbsTileX, (real32)AbsTileY, (real32) AbsTileZ);
	world_position Result = MapIntoChunkSpace(World,BasePos,Offset);

	/*Result.Offset_.X = (real32) ((AbsTileX - TILES_PER_CHUNK / 2) - (Result.ChunkX * TILES_PER_CHUNK))
			* World->TileSideInMeters;
	Result.Offset_.Y = (real32) ((AbsTileY - TILES_PER_CHUNK / 2) - (Result.ChunkY * TILES_PER_CHUNK))
			* World->TileSideInMeters;
	Result.Offset_.Z = 0.0f;*/

	return (Result);
}

inline world_position CenteredChunkPoint(uint32 ChunkX, uint32 ChunkY, uint32 ChunkZ) {
	world_position Result = { };

	Result.ChunkX = ChunkX;
	Result.ChunkY = ChunkY;
	Result.ChunkZ = ChunkZ;

	return (Result);
}

inline void ChangeEntityLocationRaw(memory_arena *Arena, world *World, uint32 LowEntityIndex, world_position *OldP,
		world_position *NewP) {
	//Todo shouldnt this map into high immediatly when in camera bounds?
	if (OldP && NewP && AreInSameChunk(World, OldP, NewP)) {
		// NOTE(casey): Leave entity where it is
	} else {
		if (OldP) {
			// NOTE(casey): Pull the entity out of its old entity block
			world_chunk *Chunk = GetWorldChunk(World, OldP->ChunkX, OldP->ChunkY, OldP->ChunkZ);
			Assert(Chunk);
			if (Chunk) {
				bool32 NotFound = true;
				world_entity_block *FirstBlock = &Chunk->FirstBlock;
				for (world_entity_block *Block = FirstBlock; NotFound && Block; Block = Block->Next) {
					for (uint32 Index = 0; Index < Block->EntityCount && NotFound; ++Index) {
						if (Block->LowEntityIndex[Index] == LowEntityIndex) {
							Assert(FirstBlock->EntityCount > 0);
							Block->LowEntityIndex[Index] = FirstBlock->LowEntityIndex[--FirstBlock->EntityCount];
							if (FirstBlock->EntityCount == 0) {
								if (FirstBlock->Next) {
									world_entity_block *NextBlock = FirstBlock->Next;
									*FirstBlock = *NextBlock;

									NextBlock->Next = World->FirstFree;
									World->FirstFree = NextBlock;
								}
							}
							printf("Found old entity, removing");
							NotFound = false;
						}
					}
				}
			}
		}

		if (NewP) {
			// NOTE(casey): Insert the entity into its new entity block
			world_chunk *Chunk = GetWorldChunk(World, NewP->ChunkX, NewP->ChunkY, NewP->ChunkZ, Arena);
			Assert(Chunk);

			world_entity_block *Block = &Chunk->FirstBlock;
			if (Block->EntityCount == ArrayCount(Block->LowEntityIndex)) {
				printf("Adding NEW Block for chunk : %d,%d \n", Chunk->ChunkX, Chunk->ChunkY);
				// NOTE(casey): We're out of room, get a new block!
				world_entity_block *OldBlock = World->FirstFree;
				if (OldBlock) {
					World->FirstFree = OldBlock->Next;
				} else {
					OldBlock = PushStruct(Arena, world_entity_block);
				}

				*OldBlock = *Block;
				Block->Next = OldBlock;
				Block->EntityCount = 0;
			}
			printf("setting  Entity Index for chunk : %d,%d \n", Chunk->ChunkX, Chunk->ChunkY);
			Assert(Block->EntityCount < ArrayCount(Block->LowEntityIndex));
			Block->LowEntityIndex[Block->EntityCount++] = LowEntityIndex;
		} else {

		}
	}

}

inline void ChangeEntityLocation(memory_arena *Arena, world *World, uint32 LowEntityIndex, low_entity *LowEntity,world_position NewPInit) {

	world_position *OldP = 0;
	world_position *NewP = 0;

	if (!IsSet(&LowEntity->Sim, EntityFlag_Nonspatial) && IsValid(LowEntity->P)) {
		OldP = &LowEntity->P;
	}
	if (IsValid(NewPInit)) {
		NewP = & NewPInit;
	}
	ChangeEntityLocationRaw(Arena, World, LowEntityIndex, OldP, NewP);
	if (NewP) {
		LowEntity->P = *NewP;
		ClearFlag(&LowEntity->Sim, EntityFlag_Nonspatial);
	} else {
		AddFlag(&LowEntity->Sim, EntityFlag_Nonspatial);
		LowEntity->P = NullPosition();
	}
}
