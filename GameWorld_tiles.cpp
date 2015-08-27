#include "GameWorld.h"
#include "GameWorld_tiles.h"

internal tile_map_difference SubtractMapPosition(tile_map *TileMap, tile_map_position *A,tile_map_position *B) {

	tile_map_difference Result = {};

	v2 dTileXY = {(real32)A->AbsTileX - (real32)B->AbsTileX,  (real32)A->AbsTileY - (real32)B->AbsTileY};

	Result.dXY = TileMap->TileSideInMeters * dTileXY + (A->Offset - B->Offset);

	return Result;

}

inline tile_chunk_position GetTileChunkPos(tile_map *TileMap, uint32 AbsTileX, uint32 AbsTileY) {
	tile_chunk_position Result = { };

	Result.TileChunkX = AbsTileX >> TileMap->ChunkShift;
	Result.RelTileX = (AbsTileX & TileMap->ChunkMask);

	Result.TileChunkY = AbsTileY >> TileMap->ChunkShift;
	Result.RelTileY = (AbsTileY & TileMap->ChunkMask);

	return Result;

}

inline tile_chunk *
GetTileChunk(tile_map *TileMap, uint32 TileChunkX, uint32 TileChunkY) {
	tile_chunk *TileChunk = 0;

	if ((TileChunkX >= 0) && (TileChunkX < TileMap->TileChunkCountX) && (TileChunkY >= 0)
			&& (TileChunkY < TileMap->TileChunkCountY)) {
		TileChunk = &TileMap->TileChunks[TileChunkY * TileMap->TileChunkCountX + TileChunkX];
	}
	Assert(TileChunk);
	return TileChunk;

}

inline uint32 GetTileValue(tile_map *TileMap, tile_chunk *TileChunk, uint32 TestTileX, uint32 TestTileY) {
	uint32 Result = 0;
	if (TileChunk && TileChunk->Tiles) {
		Result = TileChunk->Tiles[TestTileY * TileMap->ChunkDim + TestTileX];
	}
	return Result;
}



inline uint32 SetTileValue(tile_map *TileMap, tile_chunk *TileChunk, uint32 TestTileX, uint32 TestTileY,uint32 Value) {
	uint32 Result = 0;
	if (TileChunk && TileChunk->Tiles) {
		TileChunk->Tiles[TestTileY * TileMap->ChunkDim + TestTileX] = Value;
	}
	return Result;
}

inline uint32 GetTileValue(tile_map *TileMap, uint32 AbsTileX, uint32 AbsTileY) {


	tile_chunk_position ChunkPos = GetTileChunkPos(TileMap, AbsTileX, AbsTileY);
	tile_chunk *TileChunk = GetTileChunk(TileMap, ChunkPos.TileChunkX, ChunkPos.TileChunkY);

	uint32 Result = GetTileValue(TileMap, TileChunk, ChunkPos.RelTileX, ChunkPos.RelTileY);
	return Result;

}

inline uint32 GetTileValue(tile_map *TileMap,tile_map_position TilePos) {
	return GetTileValue(TileMap,TilePos.AbsTileX,TilePos.AbsTileY);
}

inline bool32 IsTileValueEmpty(uint32 TileValue) {
	return (TileValue==1);
}

internal bool IsTileWorldEmpty(tile_map *TileMap, uint32 AbsTileX, uint32 AbsTileY) {

	tile_chunk_position ChunkPos = GetTileChunkPos(TileMap, AbsTileX, AbsTileY);
	tile_chunk *TileChunk = GetTileChunk(TileMap, ChunkPos.TileChunkX, ChunkPos.TileChunkY);

	uint32 TileValue = GetTileValue(TileMap, TileChunk, ChunkPos.RelTileX, ChunkPos.RelTileY);

	return IsTileValueEmpty(TileValue);

}

internal void SetTileValue(memory_arena *Arena, tile_map *TileMap, uint32 AbsTileX, uint32 AbsTileY, uint32 Value) {
	tile_chunk_position ChunkPos = GetTileChunkPos(TileMap, AbsTileX, AbsTileY);
	tile_chunk *TileChunk = GetTileChunk(TileMap, ChunkPos.TileChunkX, ChunkPos.TileChunkY);

	Assert(TileChunk);
	if (!TileChunk->Tiles) {
		uint32 TileCount = TileMap->ChunkDim*TileMap->ChunkDim;
		TileChunk->Tiles = PushArray(Arena, TileCount , uint32);
		for (uint32 TileIndex = 0; TileIndex < TileCount;TileIndex ++) {
			TileChunk->Tiles[TileIndex] = 1;
		}
	}

	SetTileValue(TileMap, TileChunk, ChunkPos.RelTileX, ChunkPos.RelTileY,Value);
}


inline void
RecanonicalizeCoord(tile_map *TileMap, uint32 *Tile, real32 *TileRel) {
	int32 Offset = RoundReal32ToInt32(*TileRel / TileMap->TileSideInMeters) ; //round pushes about half over
	*Tile+=Offset;
	*TileRel -= Offset*TileMap->TileSideInMeters; //TODO: Watch out for rounding errors!!

	Assert(*TileRel >= -0.5f*TileMap->TileSideInMeters);
	Assert(*TileRel <= 0.5f*TileMap->TileSideInMeters);
}

internal tile_map_position RecanonicalizePosition(tile_map *TileMap,tile_map_position TilePosition) {

	tile_map_position Result = TilePosition;

	RecanonicalizeCoord(TileMap,&Result.AbsTileX,&Result.Offset.X);
	RecanonicalizeCoord(TileMap,&Result.AbsTileY,&Result.Offset.Y);
	return Result;
}


inline tile_map_position Offset(tile_map *TileMap, tile_map_position CurrentPos,v2 Delta) {
	tile_map_position Result = CurrentPos;
	Result.Offset += Delta;
	Result = RecanonicalizePosition(TileMap,Result);
	return Result;
}
