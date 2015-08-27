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

#pragma pack(push,1)
struct /*__attribute__((__packed__))*/bitmap_header {
	uint16 FileType; /* File type, always 4D42h ("BM") */
	uint32 FileSize; /* Size of the file in bytes */
	uint16 Reserved1; /* Always 0 */
	uint16 Reserved2; /* Always 0 */
	uint32 BitmapOffset; /* Starting position of image data in bytes */
	uint32 Size;
	int32 Width;
	int32 Height;
	uint16 Planes;
	uint16 BitsPerPixel;
	uint32 Compression; /* Compression methods used */
	uint32 SizeOfBitmap; /* Size of bitmap in bytes */
	int32 HorzResolution; /* Horizontal resolution in pixels per meter */
	int32 VertResolution; /* Vertical resolution in pixels per meter */
	uint32 ColorsUsed; /* Number of colors in the image */
	uint32 ColorsImportant;

	uint32 RedMask; /* Mask identifying bits of red component */
	uint32 GreenMask; /* Mask identifying bits of green component */
	uint32 BlueMask;

};

#pragma pack(pop)

static loaded_bitmap LoadBmpTexture(game_memory *GameMemory, const char* BmpFileName) {
	loaded_bitmap Result = { };
	debug_read_result BmpFile = GameMemory->DebugReadEntireFile(BmpFileName); //Thread context??

	bitmap_header* BmpHeader = (bitmap_header *) BmpFile.Contents;

	// BMP color is AA BB GG RR and rows go bottom up
	// In little endian 0xRRGGBBAA - but we want 0xAARRGGBB

	uint32 AlphaMask = ~(BmpHeader->RedMask | BmpHeader->GreenMask | BmpHeader->BlueMask);

	uint32 *Pixels = (uint32 *) ((uint8 *) BmpFile.Contents + BmpHeader->BitmapOffset);
	Result.Pixels = Pixels;
	Result.Width = BmpHeader->Width;
	Result.Height = BmpHeader->Height;

	int RedShift = __builtin_ffs(BmpHeader->RedMask) - 1; //Move it to instrinsics
	int GreenShift = __builtin_ffs(BmpHeader->GreenMask) - 1;
	int BlueShift = __builtin_ffs(BmpHeader->BlueMask) - 1;
	int AlphaShift = __builtin_ffs(AlphaMask) - 1;

	uint32 *SourceDst = Pixels;
	for (int32 Y = 0; Y < BmpHeader->Height; ++Y) {
		for (int32 X = 0; X < BmpHeader->Width; ++X) {

			//FInd the numbers of positions to  >> so we can shift << 24|16|8
			uint32 C = *SourceDst;
			*SourceDst++ = ((((C >> AlphaShift) & 0xFF) << 24) | (((C >> RedShift) & 0xFF) << 16)
					| (((C >> GreenShift) & 0xFF) << 8) | (((C >> BlueShift) & 0xFF) << 0));

		}

	}
	return Result;
}

static void DrawRectangle(game_offscreen_buffer *Buffer, v2 RealMin, v2 RealMax, real32 R, real32 G, real32 B) {

	int32 MinX = RoundReal32ToInt32(RealMin.X);
	int32 MinY = RoundReal32ToInt32(RealMin.Y);
	int32 MaxX = RoundReal32ToInt32(RealMax.X);
	int32 MaxY = RoundReal32ToInt32(RealMax.Y);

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
//	uint32 ColorBlue = 0xFF0000FF;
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

internal void DrawBitmap(game_offscreen_buffer *Buffer, loaded_bitmap BitMap, real32 RealX, real32 RealY, int32 AlignX =
		0, int32 AlignY = 0) {

	RealX -= (real32) AlignX;
	RealY -= (real32) AlignY;

	int32 MinX = RoundReal32ToInt32(RealX);
	int32 MinY = RoundReal32ToInt32(RealY);
	int32 MaxX = RoundReal32ToInt32(RealX + (real32) BitMap.Width);
	int32 MaxY = RoundReal32ToInt32(RealY + (real32) BitMap.Height);

	int32 SourceOffsetX = 0;
	if (MinX < 0) {
		SourceOffsetX -= MinX;
		MinX = 0;
	}
	int32 SourceOffsetY = 0;
	if (MinY < 0) {
		SourceOffsetY -= MinY;
		MinY = 0;
	}
	if (MaxX > (int32) Buffer->Width)
		MaxX = Buffer->Width;
	if (MaxY > (int32) Buffer->Height)
		MaxY = Buffer->Height;

	uint32* SourceRow = BitMap.Pixels + BitMap.Width * (BitMap.Height - 1);
	SourceRow += -SourceOffsetY * BitMap.Width + SourceOffsetX;

	uint8* DestRow = (uint8*) (Buffer->Memory) + (MinX * 4) + (MinY * Buffer->Pitch);

	for (int32 Y = MinY; Y < MaxY; ++Y) {
		uint32* Dest = (uint32*) (DestRow);
		uint32* Source = SourceRow;
		for (int32 X = MinX; X < MaxX; ++X) {

			real32 A = (real32) ((*Source >> 24) & 0xFF) / 255.0f;
			real32 SR = (real32) ((*Source >> 16) & 0xFF);
			real32 SG = (real32) ((*Source >> 8) & 0xFF);
			real32 SB = (real32) ((*Source >> 0) & 0xFF);

			real32 DR = (real32) ((*Dest >> 16) & 0xFF);
			real32 DG = (real32) ((*Dest >> 8) & 0xFF);
			real32 DB = (real32) ((*Dest >> 0) & 0xFF);

			real32 R = (1.0f - A) * DR + A * SR;
			real32 G = (1.0f - A) * DG + A * SG;
			real32 B = (1.0f - A) * DB + A * SB;

			*Dest = (uint32) (R + 0.5f) << 16 | (uint32) (G + 0.5f) << 8 | (uint32) (B + 0.5f) << 0;
			Dest++;
			Source++;
		}
		DestRow += Buffer->Pitch;
		SourceRow -= BitMap.Width;
	}
}

internal bool32 TestWall(real32 WallX, real32 RelX, real32 RelY, real32 PlayerDeltaX, real32 PlayerDeltaY, real32 *tMin,
		real32 MinY, real32 MaxY) {
	real32 tEpsilon = 0.0001f;
	if (PlayerDeltaX != 0.0f) {
		real32 tResult = (WallX - RelX) / PlayerDeltaX;
		real32 Y = RelY + tResult * PlayerDeltaY;
		if ((tResult > 0) && (*tMin > tResult)) {
			if ((Y >= MinY) && (Y <= MaxY)) {
				*tMin = Maximum(0.0f, tResult - tEpsilon);
				return true;
			}
		}
	}
	return false;
}
//velocity
internal void MovePlayer(game_state* GameState, entity *Entity, real32 dt, v2 ddP) {

	tile_map *TileMap = GameState->World->TileMap;

	real32 ddPLength = LengthSq(ddP);
	if (ddPLength > 1.0f) {
		ddP *= (1.0f / SquareRoot(ddPLength));
	}

	ddP *= 40.0f;
	ddP += -3.0f * Entity->dP;
	//printf("ddP :%.02f:%.02f\n", ddP.X, ddP.Y);

	tile_map_position OldPlayerP = Entity->P;
	tile_map_position NewPlayerP = OldPlayerP;
	v2 PlayerDelta = (0.5f * ddP * Square(dt) + Entity->dP * dt);
	NewPlayerP.Offset += PlayerDelta;

	Entity->dP = ddP * dt + Entity->dP;
	//printf("Player Vel : %.02f - .%02f\n", Entity->dP.X, Entity->dP.Y);
	//TODO : first check coord for hit and then replace

	NewPlayerP = RecanonicalizePosition(TileMap, NewPlayerP);
	//tile_map_position PlayerLeftP = NewPlayerP;

#if 0 //old collision detection
	PlayerLeftP.Offset.X -= 0.5f * Entity->Width;
	PlayerLeftP = RecanonicalizePosition(TileMap, PlayerLeftP);
	tile_map_position PlayerRightP = NewPlayerP;
	PlayerRightP.Offset.X += 0.5f * Entity->Width;
	PlayerRightP = RecanonicalizePosition(TileMap, PlayerRightP);

	bool32 Bottom = IsTileWorldEmpty(TileMap, NewPlayerP.AbsTileX, NewPlayerP.AbsTileY);
	bool32 Left = IsTileWorldEmpty(TileMap, PlayerLeftP.AbsTileX, PlayerLeftP.AbsTileY);
	bool32 Right = IsTileWorldEmpty(TileMap, PlayerRightP.AbsTileX, PlayerRightP.AbsTileY);
	if (Bottom && Left && Right) {
		Entity->P = NewPlayerP;
	} else {
		v2 r = {0, 1}; // walls are {1,0} {-1,0} ....
		Entity->dP = Entity->dP - 1 * Inner(Entity->dP, r) * r;// 1 X for gliding on wall, 2 x for bouncing of wall
	}
#else
	uint32 MinTileX = Minimum(OldPlayerP.AbsTileX, NewPlayerP.AbsTileX);
	uint32 MinTileY = Minimum(OldPlayerP.AbsTileY, NewPlayerP.AbsTileY);
	uint32 MaxTileX = Maximum(OldPlayerP.AbsTileX, NewPlayerP.AbsTileX);
	uint32 MaxTileY = Maximum(OldPlayerP.AbsTileY, NewPlayerP.AbsTileY);

	int32 EntityTileWidth = CeilReal32ToInt32(Entity->Width * TileMap->TileSideInMeters);
	int32 EntityTileHeight = CeilReal32ToInt32(Entity->Height * TileMap->TileSideInMeters);

	MinTileX -= EntityTileWidth;
	MinTileY -= EntityTileHeight;
	MaxTileX += EntityTileWidth;
	MaxTileY += EntityTileHeight;

	real32 tRemaining = 1.0f;
	for (uint32 Iterations = 0; Iterations < 4 && tRemaining > 0.0f; Iterations++) {

		real32 tMin = tRemaining;
		v2 WallNormal = { };
		for (uint32 AbsTileY = MinTileY; AbsTileY != MaxTileY; ++AbsTileY) {
			for (uint32 AbsTileX = MinTileX; AbsTileX != MaxTileX; ++AbsTileX) {

				tile_map_position TestTileP = { AbsTileX, AbsTileY };
				uint32 TileValue = GetTileValue(TileMap, TestTileP);
				if (!IsTileValueEmpty(TileValue)) {

					real32 DiameterW = TileMap->TileSideInMeters + Entity->Width;
					real32 DiameterH = TileMap->TileSideInMeters + Entity->Height;

					v2 MinCorner = -0.5f * v2 { DiameterW, DiameterH };
					v2 MaxCorner = 0.5f * v2 { DiameterW, DiameterH };

					tile_map_difference RelOldPlayerP = SubtractMapPosition(TileMap, &OldPlayerP, &TestTileP);
					v2 Rel = RelOldPlayerP.dXY;

					//Note: Test all four wall and take the minimum t

					if (TestWall(MinCorner.X, Rel.X, Rel.Y, PlayerDelta.X, PlayerDelta.Y, &tMin, MinCorner.Y,
							MaxCorner.Y)) { //Test against LeftWall
						WallNormal = {-1.0f,0.0f};
					}

					if (TestWall(MaxCorner.X, Rel.X, Rel.Y, PlayerDelta.X, PlayerDelta.Y, &tMin, MinCorner.Y,
							MaxCorner.Y)) { //Test against RightWall
						WallNormal = {1.0f,0.0f};
					}
					if (TestWall(MinCorner.Y, Rel.Y, Rel.X, PlayerDelta.Y, PlayerDelta.X, &tMin, MinCorner.X,
							MaxCorner.X)) { //Test against TopWall
						WallNormal = {0.0f,-1.0f};
					}
					if (TestWall(MaxCorner.Y, Rel.Y, Rel.X, PlayerDelta.Y, PlayerDelta.X, &tMin, MinCorner.X,
							MaxCorner.X)) { //Test against BottomWall
						WallNormal = {0.0f,1.0f};
					}
				}
			}
		}

		Entity->P = Offset(TileMap,Entity->P, tMin * PlayerDelta);
		Entity->dP = Entity->dP - 1 * Inner(Entity->dP, WallNormal) * WallNormal;
		PlayerDelta = PlayerDelta- 1 * Inner(PlayerDelta, WallNormal) * WallNormal;
		tRemaining -= tMin;

	}


#endif

}

extern "C" GAME_UPDATE_AND_RENDER(GameUpdateAndRender) {

	game_state *GameState = (game_state*) GameMemory->PermanentStorage;

	if (!GameMemory->IsInitialized) {

		GameState->BackDrop = LoadBmpTexture(GameMemory, "data/test/game-background.bmp");
		GameState->HeroHead = LoadBmpTexture(GameMemory, "data/test/test-head.bmp");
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


		TileMap->TileSideInMeters = 1.4f;
		TileMap->TileSideInPixels = 60;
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

					if ((TileX == (TilesPerWidth - 1)) && (!doorRight || (TileY != TilesPerHeight / 2))) {
						TileValue = 2;
					}

					if ((TileY == 0) && (!doorBottom || TileX != (TilesPerWidth / 2))) {
						TileValue = 2;
					}

					if ((TileY == (TilesPerHeight - 1)) && (!doorTop || (TileX != TilesPerWidth / 2))) {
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

		GameState->CameraP.AbsTileX = 23 / 2;
		GameState->CameraP.AbsTileY = 13 / 2;

		entity Entity = { }; //Multiple players and/or monsters
		GameState->Player = Entity;
		GameState->Player.P.AbsTileX = 1;
		GameState->Player.P.AbsTileY = 3;
		GameState->Player.P.Offset.X = 0.0f;
		GameState->Player.P.Offset.Y = 0.0f;
		GameState->Player.Height = 0.75f; //meters
		GameState->Player.Width = 0.75f; //meters

		GameMemory->IsInitialized = true;
	}

	world *World = GameState->World;
	tile_map *TileMap = World->TileMap;

	//playerpos

	v2 ddPlayer = { 0.0f, 0.0f };

	if (GameInput->Controllers[0].Up.EndedDown) {
		ddPlayer.Y = 1.0f;
	}
	if (GameInput->Controllers[0].Down.EndedDown) {
		ddPlayer.Y = -1.0f;
	}
	if (GameInput->Controllers[0].Left.EndedDown) {
		ddPlayer.X = -1.0f;
	}
	if (GameInput->Controllers[0].Right.EndedDown) {
		ddPlayer.X = 1.0f;
	}

	MovePlayer(GameState, &GameState->Player, GameInput->dtForFrame, ddPlayer);

	tile_map_difference DiffC = SubtractMapPosition(TileMap, &GameState->Player.P, &GameState->CameraP);

	if (DiffC.dXY.X > (12.0f * TileMap->TileSideInMeters)) {
		GameState->CameraP.AbsTileX += 23;
	}
	if (DiffC.dXY.X < (-12.0f * TileMap->TileSideInMeters)) {
		GameState->CameraP.AbsTileX -= 23;
	}

	if (DiffC.dXY.Y > (7.0f * TileMap->TileSideInMeters)) {
		GameState->CameraP.AbsTileY += 13;
	}
	if (DiffC.dXY.Y < (-7.0f * TileMap->TileSideInMeters)) {
		GameState->CameraP.AbsTileY -= 13;
	}

	//printf("PlayerPos: %d,%d - %.02f,%.02f\n", GameState->PlayerP.AbsTileX,GameState->PlayerP.AbsTileY,GameState->PlayerP.OffsetX,GameState->PlayerP.OffsetY);

	DrawRectangle(BackBuffer, v2 { 0.0f, 0.0f }, v2 { (real32) BackBuffer->Width, (real32) BackBuffer->Height }, 1.0f,
			0.0f, 1.0f);
	DrawBitmap(BackBuffer, GameState->BackDrop, 0, 0);
	real32 CenterX = 0.5f * (real32) BackBuffer->Width;
	real32 CenterY = 0.5f * (real32) BackBuffer->Height;

	// Draw around the players position
	for (int32 RelRow = -8; RelRow < 8; ++RelRow) {
		for (int32 RelColumn = -12; RelColumn < 13; ++RelColumn) {

			uint32 Row = GameState->CameraP.AbsTileY + RelRow;
			uint32 Column = GameState->CameraP.AbsTileX + RelColumn;
			real32 Gray = 0.5f;
			uint32 TileValue = GetTileValue(TileMap, Column, Row);
			if (TileValue > 1) {
				if (TileValue == 2) {
					Gray = 1.0f;
				}

				if ((GameState->CameraP.AbsTileX == Column) && (GameState->CameraP.AbsTileY == Row)) {
					Gray = 0.0f;
				}

				v2 TileSide = { 0.5f * TileMap->TileSideInPixels, 0.5f * TileMap->TileSideInPixels };

				v2 Cen = { CenterX - TileMap->MetersToPixels * GameState->CameraP.Offset.X
						+ ((real32) RelColumn) * TileMap->TileSideInPixels, CenterY
						+ TileMap->MetersToPixels * GameState->CameraP.Offset.Y
						- ((real32) RelRow) * TileMap->TileSideInPixels };

				v2 Min = Cen - TileSide;
				v2 Max = Cen + TileSide;

				DrawRectangle(BackBuffer, Min, Max, Gray, Gray, Gray);
			}

		}
	}

	tile_map_difference Diff = SubtractMapPosition(TileMap, &GameState->Player.P, &GameState->CameraP);

	real32 PlayerGroundX = CenterX + TileMap->MetersToPixels * Diff.dXY.X;
	real32 PlayerGroundY = CenterY - TileMap->MetersToPixels * Diff.dXY.Y;

	v2 PlayerLeftTop = { PlayerGroundX - (0.5f * (GameState->Player.Width * TileMap->MetersToPixels)), PlayerGroundY
			- (0.5f * GameState->Player.Height * TileMap->MetersToPixels) };

	v2 PlayerWidthHeight = { GameState->Player.Width, GameState->Player.Height };
	DrawRectangle(BackBuffer, PlayerLeftTop, PlayerLeftTop + TileMap->MetersToPixels * PlayerWidthHeight, 1.0f, 1.0f,
			0.0f);

	int32 AlignX = 66;
	int32 AlignY = 112;
	DrawBitmap(BackBuffer, GameState->HeroHead, PlayerGroundX, PlayerGroundY, AlignX, AlignY);

}

