/*
 * GameWorld.cpp

 *
 *  Created on: Jul 30, 2015
 *      Author: jvanbro
 */

#include <stdio.h>
#include <stdlib.h>

#include "GameWorld.h"
#include "GameWorld_world.cpp"
#include "GameWorld_sim_region.cpp"
#include "GameWorld_entity.cpp"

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

static void DrawRectangle(game_offscreen_buffer *Buffer, v2 RealMin, v2 RealMax, real32 R, real32 G, real32 B,
		bool32 Filled = true) {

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
	uint8 *Row = ((uint8*) Buffer->Memory + MinY * Buffer->Pitch);
	for (int32 Y = MinY; Y < MaxY; ++Y) {
		uint32 *Pixel = (uint32*) Row + MinX;
		for (int32 X = MinX; X < MaxX; ++X) {
#if 0
			if (Y==MinY || X==MinX || Y==MaxY-1 || X==MaxX-1)
			*Pixel++ = ColorBlue;
			else
#endif
			if (Filled) {
				*Pixel++ = Color;
			} else {
				if (Y <= MinY || X <= MinX || Y >= MaxY - 1 || X >= MaxX - 1) {
					*Pixel++ = Color;
				} else {
					*Pixel++;
				}

			}

		}
		Row += Buffer->Pitch;
	}

}

internal void DrawBitmap(game_offscreen_buffer *Buffer, loaded_bitmap *BitMap, real32 RealX, real32 RealY,
		real32 CAlpha = 1.0f) {
	int32 MinX = RoundReal32ToInt32(RealX);
	int32 MinY = RoundReal32ToInt32(RealY);
	int32 MaxX = RoundReal32ToInt32(RealX + (real32) BitMap->Width);
	int32 MaxY = RoundReal32ToInt32(RealY + (real32) BitMap->Height);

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

	uint32* SourceRow = BitMap->Pixels + BitMap->Width * (BitMap->Height - 1);
	SourceRow += -SourceOffsetY * BitMap->Width + SourceOffsetX;

	uint8* DestRow = (uint8*) (Buffer->Memory) + (MinX * 4) + (MinY * Buffer->Pitch);

	for (int32 Y = MinY; Y < MaxY; ++Y) {
		uint32* Dest = (uint32*) (DestRow);
		uint32* Source = SourceRow;
		for (int32 X = MinX; X < MaxX; ++X) {

			real32 A = (real32) ((*Source >> 24) & 0xFF) / 255.0f;
			A *= CAlpha;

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
		SourceRow -= BitMap->Width;
	}
}

struct add_low_entity_result {
	uint32 LowIndex;
	low_entity *Low;
};

internal add_low_entity_result AddLowEntity(game_state *GameState, entity_type Type, world_position P) {
	// entities is a [] so initialized on the stack somewhere/somehow
	Assert(GameState->LowEntityCount < ArrayCount(GameState->LowEntities));

	uint32 LowEntityIndex = GameState->LowEntityCount++;

	low_entity *EntityLow = GameState->LowEntities + LowEntityIndex;
	*EntityLow = {};
	EntityLow->Sim.Type = Type;
	EntityLow->P = NullPosition();

	ChangeEntityLocation(&GameState->WorldArena, GameState->World, LowEntityIndex, EntityLow, P);

	add_low_entity_result Result = { };
	Result.Low = EntityLow;
	Result.LowIndex = LowEntityIndex;
	return Result;
}

//or projecttile ??
internal add_low_entity_result AddSword(game_state *GameState) { //, int32 AbsTileX, int32 AbsTileY, int32 AbsTileZ) {
	add_low_entity_result Result = AddLowEntity(GameState, EntityType_Sword, NullPosition());
	low_entity *EntityLow = Result.Low;

	EntityLow->Sim.Dim.Y = 0.5f;
	EntityLow->Sim.Dim.X = 1.0f;

	//No collides on sword
	AddFlags(&EntityLow->Sim, EntityFlag_Moveable);

	return Result;

}

internal add_low_entity_result AddPlayer(game_state *GameState) {

	add_low_entity_result Result = AddLowEntity(GameState, EntityType_Player, GameState->CameraP);
	low_entity *EntityLow = Result.Low;

	EntityLow->Sim.Dim.Y = 0.5f; //meters
	EntityLow->Sim.Dim.X = 1.0f; //meters

	EntityLow->Sim.HitPointMax = 200;
	EntityLow->Sim.HitPoints = EntityLow->Sim.HitPointMax;

	add_low_entity_result Sword = AddSword(GameState);
	EntityLow->Sim.Sword.Index = Sword.LowIndex;

	AddFlags(&EntityLow->Sim, EntityFlag_Collides | EntityFlag_Moveable);

	GameState->CameraFollowingEntityIndex = Result.LowIndex; //just the same as the player.

	return Result;
}

internal add_low_entity_result AddWall(game_state *GameState, int32 AbsTileX, int32 AbsTileY, int32 AbsTileZ) {

	world_position P = ChunkPositionFromTilePosition(GameState->World, AbsTileX, AbsTileY, AbsTileZ);
	add_low_entity_result Result = AddLowEntity(GameState, EntityType_Wall, P);
	low_entity *EntityLow = Result.Low;


	EntityLow->Sim.Dim.X = GameState->World->TileSideInMeters;
	EntityLow->Sim.Dim.Y = EntityLow->Sim.Dim.X;

	AddFlags(&EntityLow->Sim, EntityFlag_Collides);

	return Result;

}

internal add_low_entity_result AddStair(game_state *GameState, int32 AbsTileX, int32 AbsTileY, int32 AbsTileZ) {

	world_position P = ChunkPositionFromTilePosition(GameState->World, AbsTileX, AbsTileY, AbsTileZ,
			V3(0.0f, 0.0f, 0.5f * GameState->World->TileDepthInMeters));
	add_low_entity_result Result = AddLowEntity(GameState, EntityType_Stairwell, P);
	low_entity *EntityLow = Result.Low;


	EntityLow->Sim.Dim.X = GameState->World->TileSideInMeters;
	EntityLow->Sim.Dim.Y = 2.0f* EntityLow->Sim.Dim.X;
	EntityLow->Sim.Dim.Z = GameState->World->TileDepthInMeters;

	AddFlags(&EntityLow->Sim, EntityFlag_Collides);

	return Result;

}

internal add_low_entity_result AddMonster(game_state *GameState, int32 AbsTileX, int32 AbsTileY, int32 AbsTileZ) {

	world_position P = ChunkPositionFromTilePosition(GameState->World, AbsTileX, AbsTileY, AbsTileZ);
	add_low_entity_result Result = AddLowEntity(GameState, EntityType_Monster, P);
	low_entity *EntityLow = Result.Low;


	EntityLow->Sim.Dim.Y = 0.5f;
	EntityLow->Sim.Dim.X = 1.0f;

	EntityLow->Sim.HitPointMax = 100;
	EntityLow->Sim.HitPoints = EntityLow->Sim.HitPointMax;

	AddFlags(&EntityLow->Sim, EntityFlag_Moveable | EntityFlag_Collides);

	return Result;

}

internal add_low_entity_result AddFamiliar(game_state *GameState, int32 AbsTileX, int32 AbsTileY, int32 AbsTileZ) {

	world_position P = ChunkPositionFromTilePosition(GameState->World, AbsTileX, AbsTileY, AbsTileZ);
	add_low_entity_result Result = AddLowEntity(GameState, EntityType_Familiar, P);
	low_entity *EntityLow = Result.Low;


	EntityLow->Sim.Dim.Y = 0.5f;
	EntityLow->Sim.Dim.X = 1.0f;

	AddFlags(&EntityLow->Sim, EntityFlag_Collides | EntityFlag_Moveable);
	return Result;

}

inline void PushPiece(entity_visible_piece_group *Group, loaded_bitmap *Bitmap, v2 Offset, real32 OffsetZ, v2 Align,
		v2 Dim, v4 Color, bool32 Filled, real32 EntityZC) {
	Assert(Group->Count < ArrayCount(Group->Pieces));
	entity_visible_piece *Piece = Group->Pieces + Group->Count++;
	Piece->Bitmap = Bitmap;
	Piece->Offset = Group->GameState->MetersToPixels * V2(Offset.X, -Offset.Y) - Align;
	Piece->OffsetZ = Group->GameState->MetersToPixels * OffsetZ;
	Piece->EntityZC = EntityZC;
	Piece->R = Color.R;
	Piece->G = Color.G;
	Piece->B = Color.B;
	Piece->A = Color.A;
	Piece->Filled = Filled;
	Piece->Dim = Dim;
}

inline void PushBitmap(entity_visible_piece_group *Group, loaded_bitmap *Bitmap, v2 Offset, real32 OffsetZ, v2 Align,
		real32 Alpha = 1.0f, real32 EntityZC = 1.0f) {

	PushPiece(Group, Bitmap, Offset, OffsetZ, Align, V2(0, 0), V4(1.0f, 1.0f, 1.0f, Alpha), true, EntityZC);
}

inline void PushRect(entity_visible_piece_group *Group, v2 Offset, real32 OffsetZ, v2 Dim, v4 Color, bool32 Filled,
		real32 EntityZC = 1.0f) {
	PushPiece(Group, 0, Offset, OffsetZ, V2(0, 0), Dim, Color, Filled, EntityZC);
}

/*inline entity EntityFromHighIndex(game_state *GameState, uint32 HighEntityIndex) {
 entity Result = { };

 if (HighEntityIndex) {
 Assert(HighEntityIndex < ArrayCount(GameState->HighEntities_));
 Result.High = GameState->HighEntities_ + HighEntityIndex;
 Result.LowIndex = Result.High->LowEntityIndex;
 Result.Low = GameState->LowEntities + Result.LowIndex;
 }

 return (Result);
 }*/

internal void DrawHitPoints(entity_visible_piece_group *PieceGroup, sim_entity *Entity) {
	if (Entity->HitPointMax >= 1) {
		v2 HealthDim = { 1.5f, 0.2f };

		real32 hitPointPerc = (real32) Entity->HitPoints / (real32) Entity->HitPointMax;

		// between 0 and 1
		v2 HealthLeftDim = HealthDim;
		HealthLeftDim.X *= hitPointPerc;
		PushRect(PieceGroup, V2(-0.5f * (HealthDim.X - HealthLeftDim.X), -0.25f), 0.0f, HealthLeftDim,
				V4(1.0f, 0.0f, 0.0f, 1.0f), true, 0.0f);
		PushRect(PieceGroup, V2(0, -0.25f), 0.0f, HealthDim, V4(0.0f, 0.0f, 0.9f, 1.0f), false, 0.0f);

	}

}

internal void ClearCollisionRulesFor(game_state *GameState, uint32 StorageIndex) {
	// TODO(casey): Need to make a better data structure that allows
	// removal of collision rules without searching the entire table
	for (uint32 HashBucket = 0; HashBucket < ArrayCount(GameState->CollisionRuleHash); ++HashBucket) {
		for (pairwise_collision_rule **Rule = &GameState->CollisionRuleHash[HashBucket]; *Rule;) {
			if (((*Rule)->StorageIndexA == StorageIndex) || ((*Rule)->StorageIndexB == StorageIndex)) {
				pairwise_collision_rule *RemovedRule = *Rule;
				*Rule = (*Rule)->NextInHash;

				RemovedRule->NextInHash = GameState->FirstFreeCollisionRule;
				GameState->FirstFreeCollisionRule = RemovedRule;
			} else {
				Rule = &(*Rule)->NextInHash;
			}
		}
	}
}

internal void AddCollisionRule(game_state *GameState, uint32 StorageIndexA, uint32 StorageIndexB, bool32 CanCollide) {
	// TODO(casey): Collapse this with ShouldCollide
	if (StorageIndexA > StorageIndexB) {
		uint32 Temp = StorageIndexA;
		StorageIndexA = StorageIndexB;
		StorageIndexB = Temp;
	}

	// TODO(casey): BETTER HASH FUNCTION
	pairwise_collision_rule *Found = 0;
	uint32 HashBucket = StorageIndexA & (ArrayCount(GameState->CollisionRuleHash) - 1);
	for (pairwise_collision_rule *Rule = GameState->CollisionRuleHash[HashBucket]; Rule; Rule = Rule->NextInHash) {
		if ((Rule->StorageIndexA == StorageIndexA) && (Rule->StorageIndexB == StorageIndexB)) {
			Found = Rule;
			break;
		}
	}

	if (!Found) {
		Found = GameState->FirstFreeCollisionRule;
		if (Found) {
			GameState->FirstFreeCollisionRule = Found->NextInHash;
		} else {
			Found = PushStruct(&GameState->WorldArena, pairwise_collision_rule);
		}

		Found->NextInHash = GameState->CollisionRuleHash[HashBucket];
		GameState->CollisionRuleHash[HashBucket] = Found;
	}

	if (Found) {
		Found->StorageIndexA = StorageIndexA;
		Found->StorageIndexB = StorageIndexB;
		Found->CanCollide = CanCollide;
	}
}

extern "C" GAME_UPDATE_AND_RENDER(GameUpdateAndRender) {

	game_state *GameState = (game_state*) GameMemory->PermanentStorage;

	if (!GameMemory->IsInitialized) {

		AddLowEntity(GameState, EntityType_Null, NullPosition()); //TODO : Do we add Null pos to spatial map ?

		GameState->BackDrop = LoadBmpTexture(GameMemory, "data/test/game-background.bmp");
		GameState->MonsterHead = LoadBmpTexture(GameMemory, "data/test/test-head.bmp");
		GameState->Shadow = LoadBmpTexture(GameMemory, "data/test/test_hero_shadow.bmp");
		GameState->Tree = LoadBmpTexture(GameMemory, "data/test2/tree00.bmp");
		GameState->Sword = LoadBmpTexture(GameMemory, "data/test2/rock03.bmp");
		GameState->Stairs = LoadBmpTexture(GameMemory, "data/test2/stairs00.bmp");

		hero_bitmaps *Bitmap;

		Bitmap = GameState->HeroBitmaps;
		Bitmap->Head = LoadBmpTexture(GameMemory, "data/test/test_hero_right_head.bmp");
		Bitmap->Cape = LoadBmpTexture(GameMemory, "data/test/test_hero_right_cape.bmp");
		Bitmap->Torso = LoadBmpTexture(GameMemory, "data/test/test_hero_right_torso.bmp");
		Bitmap->Align = V2(72, 182);
		++Bitmap;

		Bitmap->Head = LoadBmpTexture(GameMemory, "data/test/test_hero_back_head.bmp");
		Bitmap->Cape = LoadBmpTexture(GameMemory, "data/test/test_hero_back_cape.bmp");
		Bitmap->Torso = LoadBmpTexture(GameMemory, "data/test/test_hero_back_torso.bmp");
		Bitmap->Align = V2(72, 182);
		++Bitmap;

		Bitmap->Head = LoadBmpTexture(GameMemory, "data/test/test_hero_left_head.bmp");
		Bitmap->Cape = LoadBmpTexture(GameMemory, "data/test/test_hero_left_cape.bmp");
		Bitmap->Torso = LoadBmpTexture(GameMemory, "data/test/test_hero_left_torso.bmp");
		Bitmap->Align = V2(72, 182);
		++Bitmap;

		Bitmap->Head = LoadBmpTexture(GameMemory, "data/test/test_hero_front_head.bmp");
		Bitmap->Cape = LoadBmpTexture(GameMemory, "data/test/test_hero_front_cape.bmp");
		Bitmap->Torso = LoadBmpTexture(GameMemory, "data/test/test_hero_front_torso.bmp");
		Bitmap->Align = V2(72, 182);
		++Bitmap;
		//memory_arena WorldArena = { };
		//GameState->WorldArena = &WorldArena;
		InitializeArena(&GameState->WorldArena, GameMemory->PermanentStorageSize - sizeof(game_state),
				(uint8 *) GameMemory->PermanentStorage + sizeof(game_state));

		GameState->World = PushStruct(&GameState->WorldArena, world);

		world *World = GameState->World;

		InitializeWorld(World, 1.4f);

		uint32 TilesPerWidth = 23;
		uint32 TilesPerHeight = 13;

		uint32 ScreenBaseX = 0;		//UINT16_MAX /2;
		uint32 ScreenBaseY = 0;		//UINT16_MAX /2;
		uint32 ScreenBaseZ = 0;

		uint32 ScreenX = ScreenBaseX;
		uint32 ScreenY = ScreenBaseY;
		uint32 AbsTileZ = ScreenBaseZ;

		bool doorLeft = false;
		bool doorRight = false;
		bool doorTop = false;
		bool doorBottom = false;
		bool doorUp = false;
		bool doorDown = false;
		bool CreatedZDoor = false;

		for (uint32 ScreenIndex = 0; ScreenIndex < 200; ++ScreenIndex) {

			bool CreatedZDoor = false;
			uint32 Randr;
			if (doorUp || doorDown) {
				Randr = rand() % 2;
			} else {
				if (ScreenIndex == 0)
					Randr = 2;
				else
					Randr = rand() % 3;
			}
			if (Randr == 0) {
				doorRight = true;
			} else if (Randr == 1) {
				doorTop = true;
			} else if (Randr == 2) {
				CreatedZDoor = true;
				if (AbsTileZ == ScreenBaseZ) {
					doorUp = true;
				} else {
					doorDown = true;
				}
			}

			for (uint32 TileX = 0; TileX < TilesPerWidth; ++TileX) {
				for (uint32 TileY = 0; TileY < TilesPerHeight; ++TileY) {

					uint32 AbsTileX = ScreenX * TilesPerWidth + TileX;
					uint32 AbsTileY = ScreenY * TilesPerHeight + TileY;

					bool32 DoorTile = false;
					if ((TileX == 0) && (!doorLeft || TileY != (TilesPerHeight / 2))) {
						DoorTile = true;
					}

					if ((TileX == (TilesPerWidth - 1)) && (!doorRight || (TileY != TilesPerHeight / 2))) {
						DoorTile = true;
					}

					if ((TileY == 0) && (!doorBottom || TileX != (TilesPerWidth / 2))) {
						DoorTile = true;
					}

					if ((TileY == (TilesPerHeight - 1)) && (!doorTop || (TileX != TilesPerWidth / 2))) {
						DoorTile = true;
					}
					if (DoorTile) {
						AddWall(GameState, AbsTileX, AbsTileY, AbsTileZ);
					}
					if (CreatedZDoor) {
						if ((TileX == 10) && TileY == 6) {
							AddStair(GameState, AbsTileX, AbsTileY, doorDown ? (AbsTileZ - 1) : AbsTileZ);
						}
					}
				}
			}

			doorBottom = doorTop;
			doorLeft = doorRight;
			doorRight = false;
			doorTop = false;
			if (CreatedZDoor) {
				doorDown = !doorDown;
				doorUp = !doorUp;
			} else {
				doorDown = false;
				doorUp = false;
			}

			if (Randr == 2) {
				if (AbsTileZ == ScreenBaseZ) {
					AbsTileZ = ScreenBaseZ + 1;
				} else {
					AbsTileZ = ScreenBaseZ;
				}
			} else if (Randr == 0) {
				ScreenX += 1;
			} else {
				ScreenY += 1;
			}

		}

		world_position NewCameraP = { };
		uint32 CameraTileX = ScreenBaseX * TilesPerWidth + 23 / 2;
		uint32 CameraTileY = ScreenBaseY * TilesPerHeight + 13 / 2;
		uint32 CameraTileZ = ScreenBaseZ;

		NewCameraP = ChunkPositionFromTilePosition(World, CameraTileX, CameraTileY, CameraTileZ);

		GameState->CameraP = NewCameraP;

		AddMonster(GameState, CameraTileX - 3, CameraTileY + 3, CameraTileZ);
		AddFamiliar(GameState, CameraTileX - 2, CameraTileY, CameraTileZ);

		controlled_player ConPlayer = GameState->ControlledPlayer;
		ConPlayer.EntityIndex = AddPlayer(GameState).LowIndex; //this is currently 1
		ConPlayer.ddP = V2(0, 0);
		ConPlayer.dSword = V2(0, 0);

		GameMemory->IsInitialized = true;
	}

	world *World = GameState->World;

	uint32 TileSideInPixels = 60;
	real32 MetersToPixels = (real32) TileSideInPixels / World->TileSideInMeters;
	GameState->MetersToPixels = MetersToPixels;

//playerpos
	controlled_player *ConPlayer = &GameState->ControlledPlayer;
	ConPlayer->ddP = V2(0.0f, 0.0f);
	ConPlayer->dZ = 0;
	if (GameInput->Controllers[0].Up.EndedDown) {
		ConPlayer->ddP.Y = 1.0f;
	}
	if (GameInput->Controllers[0].Down.EndedDown) {
		ConPlayer->ddP.Y = -1.0f;
	}
	if (GameInput->Controllers[0].Left.EndedDown) {
		ConPlayer->ddP.X = -1.0f;
	}
	if (GameInput->Controllers[0].Right.EndedDown) {
		ConPlayer->ddP.X = 1.0f;
	}
	ConPlayer->dSword = V2(0, 0);
	if (GameInput->Controllers[0].ActionUp.EndedDown) {
		ConPlayer->dSword = V2(0.0f, 1.0f);
	}
	if (GameInput->Controllers[0].ActionDown.EndedDown) {
		ConPlayer->dSword = V2(0.0f, -1.0f);
	}
	if (GameInput->Controllers[0].ActionLeft.EndedDown) {
		ConPlayer->dSword = V2(-1.0f, 0.0f);
	}
	if (GameInput->Controllers[0].ActionRight.EndedDown) {
		ConPlayer->dSword = V2(1.0f, 0.0f);
	}
	if (GameInput->Controllers[0].Space.EndedDown) {
		ConPlayer->dZ = 3.0f;
	}
	real32 dt = GameInput->dtForFrame;

	int32 TileSpanX = 23 * 3;
	int32 TileSpanY = 13 * 3;
	int32 TileSpanZ = 1;
	rectangle3 CameraBounds = RectCenterDim(V3(0, 0, 0),
			World->TileSideInMeters * V3((real32) TileSpanX, (real32) TileSpanY, (real32) TileSpanZ));

	memory_arena SimArena;
	InitializeArena(&SimArena, GameMemory->TransientStorageSize, (uint8 *) GameMemory->TransientStorage);

	sim_region *SimRegion = BeginSim(&SimArena, GameState, GameState->World, GameState->CameraP, CameraBounds, dt);

//printf("PlayerPos: %d,%d - %.02f,%.02f\n", GameState->PlayerP.AbsTileX,GameState->PlayerP.AbsTileY,GameState->PlayerP.OffsetX,GameState->PlayerP.OffsetY);

	DrawRectangle(BackBuffer, V2(0.0f, 0.0f), V2((real32) BackBuffer->Width, (real32) BackBuffer->Height), 1.0f, 0.0f,
			1.0f);
//DrawBitmap(BackBuffer, &GameState->BackDrop, 0, 0);
	real32 CenterX = 0.5f * (real32) BackBuffer->Width;
	real32 CenterY = 0.5f * (real32) BackBuffer->Height;

	sim_entity *Entity = SimRegion->Entities;
	for (uint32 EntityIndex = 0; EntityIndex < SimRegion->EntityCount; ++EntityIndex, Entity++) {
		if (Entity->Updateable) {
			entity_visible_piece_group PieceGroup;
			PieceGroup.GameState = GameState;
			PieceGroup.Count = 0;

			//low_entity *LowEntity = GameState->LowEntities + Entity->StorageIndex;

			//UpdateEntity(GameState,Entity,GameInput->dtForFrame);

			real32 ShadowAlpha = 1.0f - 0.5f * Entity->P.Z;
			if (ShadowAlpha < 0) {
				ShadowAlpha = 0.0f;
			}

			hero_bitmaps *HeroBitmaps = &GameState->HeroBitmaps[Entity->FacingDirection];
			move_spec MoveSpec = DefaultMoveSpec();
			v3 ddP = { };
			switch (Entity->Type) {

			case EntityType_Player: {

				//look up with enity the controllerPlayer, but we have only 1 curren tly!
				controlled_player *ConPlayer = &GameState->ControlledPlayer;
				if (ConPlayer->dZ != 0.0f) {
					Entity->dP.Z = ConPlayer->dZ;
				}

				MoveSpec.UnitMaxAccelVector = true;
				MoveSpec.Acceleration = 50.0f;
				MoveSpec.Drag = 8.0f;
				ddP = V3(ConPlayer->ddP, 0);

				if ((ConPlayer->dSword.X != 0.0f) || (ConPlayer->dSword.Y != 0.0f)) {
					sim_entity *Sword = Entity->Sword.Ptr;
					if (Sword && IsSet(Sword, EntityFlag_Nonspatial)) {
						Sword->DistanceLimit = 8.0f;
						MakeEntitySpatial(Sword, Entity->P, V3(ConPlayer->dSword * 20.0f, 0));
						AddCollisionRule(GameState, Sword->StorageIndex, Entity->StorageIndex, false);
					}

				}

				PushBitmap(&PieceGroup, &GameState->Shadow, V2(0, 0), 0, HeroBitmaps->Align, ShadowAlpha, 0.0f);
				PushBitmap(&PieceGroup, &HeroBitmaps->Torso, V2(0, 0), 0, HeroBitmaps->Align);
				PushBitmap(&PieceGroup, &HeroBitmaps->Cape, V2(0, 0), 0, HeroBitmaps->Align);
				PushBitmap(&PieceGroup, &HeroBitmaps->Head, V2(0, 0), 0, HeroBitmaps->Align);

				DrawHitPoints(&PieceGroup, Entity);
				break;
			}
			case EntityType_Familiar: {
				sim_entity *HeroClose = 0;
				real32 ClosestHeroDSq = Square(10.0f);
#if 0
				sim_entity *TestEntity = SimRegion->Entities;
				for (uint32 TestEntityIndex = 0; TestEntityIndex < SimRegion->EntityCount;
						++TestEntityIndex, TestEntity++) {
					if (TestEntity->Type == EntityType_Player) {
						real32 TestDSq = LengthSq(TestEntity->P - Entity->P);
						if (TestDSq < ClosestHeroDSq) {
							HeroClose = TestEntity;
							ClosestHeroDSq = TestDSq;
						}
						break;

					}
				}
#endif
				if (HeroClose && (ClosestHeroDSq > Square(3.0f))) {
					real32 Acceleration = 0.5f;
					real32 OneOverLength = Acceleration / SquareRoot(ClosestHeroDSq);
					ddP = OneOverLength * (HeroClose->P - Entity->P);

				}

				MoveSpec.UnitMaxAccelVector = true;
				MoveSpec.Acceleration = 50.0f;
				MoveSpec.Drag = 20.0f;

				Entity->tBob += dt;
				if (Entity->tBob > (2.0f * Pi32)) {
					Entity->tBob = 0.0f;
				}
				real32 tSin = Sin(2.0f * Entity->tBob);
				PushBitmap(&PieceGroup, &GameState->Shadow, V2(0, 0), 0, HeroBitmaps->Align,
						(0.5f * ShadowAlpha) + 0.2f * tSin, 0.0f);
				PushBitmap(&PieceGroup, &HeroBitmaps->Head, V2(0, 0), 0.25f * tSin, HeroBitmaps->Align);

				break;
			}
			case EntityType_Monster: {

				PushBitmap(&PieceGroup, &GameState->Shadow, V2(0, 0), 0, HeroBitmaps->Align, ShadowAlpha, 0.0f);
				PushBitmap(&PieceGroup, &HeroBitmaps->Torso, V2(0, 0), 0, HeroBitmaps->Align);
				DrawHitPoints(&PieceGroup, Entity);
				break;
			}
			case EntityType_Wall: {
				PushBitmap(&PieceGroup, &GameState->Tree, V2(0, 0), 0, V2(40, 80));
				break;
			}
			case EntityType_Stairwell: {
				PushBitmap(&PieceGroup, &GameState->Stairs, V2(0, 0), 0, V2(30, 60));
				PushRect(&PieceGroup, V2(0, 0), 0, Entity->Dim.XY, V4(0, 0, 1, 1), false);
				break;
			}
			case EntityType_Sword: {

				MoveSpec.UnitMaxAccelVector = false;
				MoveSpec.Acceleration = 0.0f;
				MoveSpec.Drag = 0.0f;

				if (Entity->DistanceLimit == 0.0f) {
					MakeEntityNonSpatial(Entity);
					ClearCollisionRulesFor(GameState, Entity->StorageIndex);
				}

				PushBitmap(&PieceGroup, &GameState->Shadow, V2(0, 0), 0, HeroBitmaps->Align, ShadowAlpha, 0.0f);
				PushBitmap(&PieceGroup, &GameState->Sword, V2(0, 0), 0, V2(29, 10));
				break;
			}

			}
			if (!IsSet(Entity, EntityFlag_Nonspatial) && (IsSet(Entity, EntityFlag_Moveable))) {
				MoveEntity(GameState, SimRegion, Entity, GameInput->dtForFrame, &MoveSpec, ddP);
			}

			real32 ZFudge= (1.0f + 0.1f*Entity->P.Z);

			real32 EntityGroundPointX = CenterX + MetersToPixels * ZFudge*Entity->P.X;
			real32 EntityGroundPointY = CenterY - MetersToPixels * ZFudge*Entity->P.Y;
			real32 EntityZ = -MetersToPixels * Entity->P.Z;
#if 0
			v2 PlayerLeftTop = {PlayerGroundPointX - 0.5f*MetersToPixels*LowEntity->Width,
				PlayerGroundPointY - 0.5f*MetersToPixels*LowEntity->Height};
			v2 EntityWidthHeight = {LowEntity->Width, LowEntity->Height};
			DrawRectangle(Buffer, PlayerLeftTop, PlayerLeftTop + 0.9f*MetersToPixels*EntityWidthHeight,
					1.0f, 1.0f, 0.0f);
#endif
			for (uint32 PieceIndex = 0; PieceIndex < PieceGroup.Count; ++PieceIndex) {
				entity_visible_piece *Piece = PieceGroup.Pieces + PieceIndex;
				v2 Center = { EntityGroundPointX + Piece->Offset.X, EntityGroundPointY + Piece->Offset.Y
						+ Piece->OffsetZ + Piece->EntityZC * EntityZ };
				if (Piece->Bitmap) {
					DrawBitmap(BackBuffer, Piece->Bitmap, Center.X, Center.Y, Piece->A);
				} else {
					v2 HalfDim = 0.5f * MetersToPixels * Piece->Dim;
					DrawRectangle(BackBuffer, Center - HalfDim, Center + HalfDim, Piece->R, Piece->G, Piece->B,
							Piece->Filled);
				}
			}
		}
	}

	EndSim(SimRegion, GameState);
}

