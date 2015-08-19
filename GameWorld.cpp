/*
 * GameWorld.cpp

 *
 *  Created on: Jul 30, 2015
 *      Author: jvanbro
 */

#include <stdio.h>
#include <stdlib.h>

#include "GameWorld.h"
#include "GameWorld_tiles.h"
#include "GameWorld_tiles.cpp"

internal void InitializeArena(memory_arena *Arena, size_t Size, uint8* BaseStorage) {
	Arena->Size = Size;
	Arena->Base = BaseStorage;
	Arena->Used = 0;
}

static void DrawRectangle(game_offscreen_buffer *Buffer, real32 RealMinX, real32 RealMinY, real32 RealMaxX,
		real32 RealMaxY, real32 R, real32 G, real32 B) {

	int32 MinX = roundf(RealMinX);
	int32 MinY = roundf(RealMinY);
	int32 MaxX = roundf(RealMaxX);
	int32 MaxY = roundf(RealMaxY);

	if (MinX < 0)
		MinX = 0;
	if (MinY < 0)
		MinY = 0;
	if (MaxX > (int32) Buffer->Width)
		MaxX = Buffer->Width;
	if (MaxY > (int32) Buffer->Height)
		MaxY = Buffer->Height;

	uint32 Color = (RoundReal32ToInt32(R * 255.0f) << 16) | (RoundReal32ToInt32(G * 255.0f) << 8)
			| (RoundReal32ToInt32(B * 255.0f) << 0);
	uint32 ColorBlue = 0xFF0000FF;
	uint8 *Row = (uint8*) (Buffer->Memory + ((MinY * Buffer->Pitch)));
	for (int32 Y = MinY; Y < MaxY; ++Y) {
		uint32 *Pixel = (uint32*) Row + MinX;
		for (int32 X = MinX; X < MaxX; ++X) {
#if 0
			if (Y==MinY || X==MinX || Y==MaxY-1 || X==MaxX-1)
			*Pixel++ = ColorBlue;
			else
#endif
			*Pixel++ = Color;

		}
		Row += Buffer->Pitch;
	}

}

extern "C" GAME_UPDATE_AND_RENDER(GameUpdateAndRender) {

	game_state *GameState = (game_state*) GameMemory->PermanentStorage;

	if (!GameMemory->IsInitialized) {

		//memory_arena WorldArena = { };
		//GameState->WorldArena = &WorldArena;
		InitializeArena(&GameState->WorldArena, GameMemory->PermanentStorageSize - sizeof(game_state),
				(uint8 *) GameMemory->PermanentStorage + sizeof(game_state));

		GameState->World = PushStruct(&GameState->WorldArena, world);

		world *World = GameState->World;

		World->TileMap = PushStruct(&GameState->WorldArena, tile_map);

		tile_map *TileMap = World->TileMap;

		TileMap->ChunkShift = 4;
		TileMap->ChunkMask = (1 << TileMap->ChunkShift) - 1;
		TileMap->ChunkDim = (1 << TileMap->ChunkShift);

		TileMap->TileChunkCountX = 128;
		TileMap->TileChunkCountY = 128;

		TileMap->TileChunks = PushArray(&GameState->WorldArena, TileMap->TileChunkCountX* TileMap->TileChunkCountY,
				tile_chunk);

		/*for (uint32 Y = 0; Y < TileMap->TileChunkCountY; ++Y) {
		 for (uint32 X = 0; X < TileMap->TileChunkCountX; ++X) {
		 TileMap->TileChunks[Y * TileMap->TileChunkCountX + X].Tiles = PushArray(&GameState->WorldArena,
		 TileMap->ChunkDim*TileMap->ChunkDim, uint32);
		 }
		 }*/

		TileMap->TileSideInMeters = 1.4f;
		TileMap->TileSideInPixels = 6;
		TileMap->MetersToPixels = (real32) TileMap->TileSideInPixels / TileMap->TileSideInMeters;

		uint32 TilesPerWidth = 23;
		uint32 TilesPerHeight = 13;

		uint32 ScreenX = 0;
		uint32 ScreenY = 0;

		bool doorLeft = false;
		bool doorRight = false;
		bool doorTop = false;
		bool doorBottom = false;

		for (uint32 ScreenIndex = 0; ScreenIndex < 100; ++ScreenIndex) {

			uint32 Randr = rand() % 2;
			if (Randr == 0) {
				doorRight = true;
			} else {
				doorTop = true;
			}

			for (uint32 TileX = 0; TileX < TilesPerWidth; ++TileX) {
				for (uint32 TileY = 0; TileY < TilesPerHeight; ++TileY) {

					uint32 AbsTileX = ScreenX * TilesPerWidth + TileX;
					uint32 AbsTileY = ScreenY * TilesPerHeight + TileY;

					uint32 TileValue = 1;
					if ((TileX == 0) && (!doorLeft || TileY != (TilesPerHeight / 2))) {
						TileValue = 2;
					}

					if ((TileX == (TilesPerWidth - 1)) &&(!doorRight || (TileY != TilesPerHeight / 2)))
					{
						TileValue = 2;
					}

					if ((TileY == 0) && (!doorBottom || TileX !=(TilesPerWidth / 2))) {
						TileValue = 2;
					}

					if ((TileY == (TilesPerHeight - 1)) &&(!doorTop || (TileX != TilesPerWidth / 2)))
					{
						TileValue = 2;
					}

					SetTileValue(&GameState->WorldArena, World->TileMap, AbsTileX, AbsTileY, TileValue);

				}
			}

			doorBottom = doorTop;
			doorLeft = doorRight;
			doorRight = false;
			doorTop = false;

			if (Randr == 0) {
				ScreenX += 1;
			} else {
				ScreenY += 1;
			}
		}

		GameState->PlayerP.AbsTileX = 6;
		GameState->PlayerP.AbsTileY = 5;
		GameState->PlayerP.TileRelX = 0.4f;
		GameState->PlayerP.TileRelY = 0.4f;

		GameMemory->IsInitialized = true;
	}

	world *World = GameState->World;
	tile_map *TileMap = World->TileMap;

	//playerpos

	real32 PlayerHeight = 1.4f; //meters
	real32 PlayerWidth = 0.75f * PlayerHeight; //meters

	real32 dPlayerX = 0.0f;
	real32 dPlayerY = 0.0f;
	if (GameInput->Controllers[0].Up.EndedDown) {
		dPlayerY = 1.0f;
	}
	if (GameInput->Controllers[0].Down.EndedDown) {
		dPlayerY = -1.0f;
	}
	if (GameInput->Controllers[0].Left.EndedDown) {
		dPlayerX = -1.0f;
	}
	if (GameInput->Controllers[0].Right.EndedDown) {
		dPlayerX = 1.0f;
	}
	dPlayerX *= 8.0f;
	dPlayerY *= 8.0f;

	tile_map_position NewPlayerP = GameState->PlayerP;

	NewPlayerP.TileRelX += GameInput->dtForFrame * dPlayerX;
	NewPlayerP.TileRelY += GameInput->dtForFrame * dPlayerY;

	//TODO : first check coord for hit and then replace

	NewPlayerP = RecanonicalizePosition(TileMap, NewPlayerP);
	tile_map_position PlayerLeftP = NewPlayerP;
	PlayerLeftP.TileRelX -= 0.5f * PlayerWidth;
	PlayerLeftP = RecanonicalizePosition(TileMap, PlayerLeftP);
	tile_map_position PlayerRightP = NewPlayerP;
	PlayerRightP.TileRelX += 0.5f * PlayerWidth;
	PlayerRightP = RecanonicalizePosition(TileMap, PlayerRightP);

	bool Bottom = IsTileWorldEmpty(TileMap, NewPlayerP.AbsTileX, NewPlayerP.AbsTileY);
	bool Left = IsTileWorldEmpty(TileMap, PlayerLeftP.AbsTileX, PlayerLeftP.AbsTileY);
	bool Right = IsTileWorldEmpty(TileMap, PlayerRightP.AbsTileX, PlayerRightP.AbsTileY);

	if (Bottom && Left && Right) {
		GameState->PlayerP = NewPlayerP;
	}

	//printf("PlayerPos: %d,%d - %.02f,%.02f\n", GameState->PlayerP.AbsTileX,GameState->PlayerP.AbsTileY,GameState->PlayerP.TileRelX,GameState->PlayerP.TileRelY);

	DrawRectangle(BackBuffer, 0.0f, 0.0f, (real32) BackBuffer->Width, (real32) BackBuffer->Height, 1.0f, 0.0f, 1.0f);

	real32 CenterX = 0.5f * (real32) BackBuffer->Width;
	real32 CenterY = 0.5f * (real32) BackBuffer->Height;

	// Draw around the players position
	for (int32 RelRow = -80; RelRow < 80; ++RelRow) {
		for (int32 RelColumn = -120; RelColumn < 130; ++RelColumn) {

			uint32 Row = GameState->PlayerP.AbsTileY + RelRow;
			uint32 Column = GameState->PlayerP.AbsTileX + RelColumn;
			real32 Gray = 0.5f;
			uint32 TileValue = GetTileValue(TileMap, Column, Row);
			if (TileValue > 0) {
				if (TileValue == 2) {
					Gray = 1.0f;
				}
				if ((GameState->PlayerP.AbsTileX == Column) && (GameState->PlayerP.AbsTileY == Row)) {
					Gray = 0.0f;
				}

				real32 CenX = CenterX - TileMap->MetersToPixels * GameState->PlayerP.TileRelX
						+ ((real32) RelColumn) * TileMap->TileSideInPixels;
				real32 CenY = CenterY + TileMap->MetersToPixels * GameState->PlayerP.TileRelY
						- ((real32) RelRow) * TileMap->TileSideInPixels;

				real32 MinX = CenX - 0.5f * TileMap->TileSideInPixels;
				real32 MinY = CenY - 0.5f * TileMap->TileSideInPixels;
				real32 MaxX = CenX + 0.5f * TileMap->TileSideInPixels;
				real32 MaxY = CenY + 0.5f * TileMap->TileSideInPixels;

				DrawRectangle(BackBuffer, MinX, MinY, MaxX, MaxY, Gray, Gray, Gray);
			}

		}
	}

	//draw player on correct position
	//tile_chunk_position ChunkPos = GetTileChunkPos(TileMap, GameState->PlayerP.AbsTileX, GameState->PlayerP.AbsTileY);

	real32 PlayerLeft = CenterX - (0.5f * (PlayerWidth * TileMap->MetersToPixels)); //TileMap->TileSideInPixels * ChunkPos.RelTileX + GameState->PlayerP.TileRelX
	//- 0.5f * TileMap->MetersToPixels;
	real32 PlayerTop = CenterY - (0.5f * PlayerHeight * TileMap->MetersToPixels);//(TileMap->TileSideInPixels * ChunkPos.RelTileY) - (GameState->PlayerP.TileRelY)
	//- (0.5f * TileMap->MetersToPixels);

	DrawRectangle(BackBuffer, PlayerLeft, PlayerTop, PlayerLeft + (TileMap->MetersToPixels * PlayerWidth),
			PlayerTop + TileMap->MetersToPixels * PlayerHeight, 1.0f, 1.0f, 0.0f);
}

