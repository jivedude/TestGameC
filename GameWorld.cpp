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

static void DrawRectangle(game_offscreen_buffer *Buffer, v2 RealMin, v2 RealMax,
		 real32 R, real32 G, real32 B) {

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

		/*for (uint32 Y = 0; Y < TileMap->TileChunkCountY; ++Y) {
		 for (uint32 X = 0; X < TileMap->TileChunkCountX; ++X) {
		 TileMap->TileChunks[Y * TileMap->TileChunkCountX + X].Tiles = PushArray(&GameState->WorldArena,
		 TileMap->ChunkDim*TileMap->ChunkDim, uint32);
		 }
		 }*/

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
		//GameState->CameraP.Offset.X = 0.4f;
		//GameState->CameraP.Offset.Y = 0.4f;

		GameState->PlayerP.AbsTileX = 1;
		GameState->PlayerP.AbsTileY = 3;
		GameState->PlayerP.Offset.X = 0.0f;
		GameState->PlayerP.Offset.Y = 0.0f;

		GameMemory->IsInitialized = true;
	}

	world *World = GameState->World;
	tile_map *TileMap = World->TileMap;

	//playerpos

	real32 PlayerHeight = 1.4f; //meters
	real32 PlayerWidth = 0.75f * PlayerHeight; //meters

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

	if ((ddPlayer.X != 0.0f) && (ddPlayer.Y != 0.0f)) {
		ddPlayer *= 0.707106781187f;
	}

	ddPlayer *= 40.0f;


	ddPlayer += -3.0f*GameState->dPlayerP;

	printf("DDPlayer :%.02f:%.02f\n",ddPlayer.X,ddPlayer.Y);
	tile_map_position NewPlayerP = GameState->PlayerP;

	NewPlayerP.Offset = (0.5f * ddPlayer *Square(GameInput->dtForFrame)+
			             GameState->dPlayerP*GameInput->dtForFrame +
						 NewPlayerP.Offset );
	GameState->dPlayerP = ddPlayer*GameInput->dtForFrame + GameState->dPlayerP;

	printf("Player Vel : %.02f - .%02f\n" ,GameState->dPlayerP.X ,GameState->dPlayerP.Y );
	//TODO : first check coord for hit and then replace

	NewPlayerP = RecanonicalizePosition(TileMap, NewPlayerP);
	tile_map_position PlayerLeftP = NewPlayerP;
	PlayerLeftP.Offset.X -= 0.5f * PlayerWidth;
	PlayerLeftP = RecanonicalizePosition(TileMap, PlayerLeftP);
	tile_map_position PlayerRightP = NewPlayerP;
	PlayerRightP.Offset.X += 0.5f * PlayerWidth;
	PlayerRightP = RecanonicalizePosition(TileMap, PlayerRightP);

	bool Bottom = IsTileWorldEmpty(TileMap, NewPlayerP.AbsTileX, NewPlayerP.AbsTileY);
	bool Left = IsTileWorldEmpty(TileMap, PlayerLeftP.AbsTileX, PlayerLeftP.AbsTileY);
	bool Right = IsTileWorldEmpty(TileMap, PlayerRightP.AbsTileX, PlayerRightP.AbsTileY);

	if (Bottom && Left && Right) {
		GameState->PlayerP = NewPlayerP;
	}

	tile_map_difference DiffC = SubtractMapPosition(TileMap, &GameState->PlayerP, &GameState->CameraP);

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

	DrawRectangle(BackBuffer, v2{0.0f, 0.0f}, v2{(real32) BackBuffer->Width, (real32) BackBuffer->Height}, 1.0f, 0.0f, 1.0f);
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


				v2 TileSide = {0.5f * TileMap->TileSideInPixels , 0.5f * TileMap->TileSideInPixels};

				v2 Cen = {CenterX - TileMap->MetersToPixels * GameState->CameraP.Offset.X
						+ ((real32) RelColumn) * TileMap->TileSideInPixels,
						  CenterY + TileMap->MetersToPixels * GameState->CameraP.Offset.Y
						- ((real32) RelRow) * TileMap->TileSideInPixels };

				v2 Min = Cen - TileSide;
				v2 Max = Cen + TileSide;

				DrawRectangle(BackBuffer, Min, Max, Gray, Gray, Gray);
			}

		}
	}

	tile_map_difference Diff = SubtractMapPosition(TileMap, &GameState->PlayerP, &GameState->CameraP);

	real32 PlayerGroundX = CenterX + TileMap->MetersToPixels * Diff.dXY.X;
	real32 PlayerGroundY = CenterY - TileMap->MetersToPixels * Diff.dXY.Y;

	v2 PlayerLeftTop =  {PlayerGroundX - (0.5f * (PlayerWidth * TileMap->MetersToPixels)),
							PlayerGroundY - (0.5f * PlayerHeight * TileMap->MetersToPixels) };

	v2 PlayerWidthHeight = {PlayerWidth, PlayerHeight};
	DrawRectangle(BackBuffer, PlayerLeftTop, PlayerLeftTop + TileMap->MetersToPixels * PlayerWidthHeight
							, 1.0f, 1.0f, 0.0f);

	int32 AlignX = 66;
	int32 AlignY = 82;
	DrawBitmap(BackBuffer, GameState->HeroHead, PlayerGroundX, PlayerGroundY, AlignX, AlignY);

	//PlayerLeft + (TileMap->MetersToPixels * PlayerWidth),
	//PlayerTop + TileMap->MetersToPixels * PlayerHeight, 1.0f, 1.0f, 0.0f);

}

