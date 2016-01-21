/*
 * GameWorld.cpp

 *
 *  Created on: Jul 30, 2015
 *      Author: jvanbro
 */

#include <stdio.h>
#include <stdlib.h>

#include "GameWorld.h"
#include "GameWorld_world.cpp" // These should only be the header files with the cpp in separate compilation steps .o result
#include "GameWorld_sim_region.cpp"
#include "GameWorld_entity.cpp"
#include "GameWorld_render_group.h"
#include "GameWorld_render_group.cpp"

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

internal v2 TopDownAlignment(loaded_bitmap *Bitmap, v2 Align) {

	Align.y = Bitmap->Height - 1 - Align.y;
	Align.x = SafeRatio0(Align.x, (real32)Bitmap->Width);
	Align.y = SafeRatio0(Align.y, (real32)Bitmap->Height);
	return Align;
}



static loaded_bitmap LoadBmpTexture(game_memory *GameMemory, const char* BmpFileName,int32 AlignX,int32 AlignY) {
	loaded_bitmap Result = { };
	debug_read_result BmpFile = GameMemory->DebugReadEntireFile(BmpFileName); //Thread context??

	bitmap_header* BmpHeader = (bitmap_header *) BmpFile.Contents;

	// BMP color is AA BB GG RR and rows go bottom up
	// In little endian 0xRRGGBBAA - but we want 0xAARRGGBB

	//real32 MetersToPixels = 42.0f;		//32.0f;//(real32) TileSideInPixels / World->TileSideInMeters;
	//real32 PixelsToMeters = 1.0f / MetersToPixels;

	uint32 AlphaMask = ~(BmpHeader->RedMask | BmpHeader->GreenMask | BmpHeader->BlueMask);

	uint32 *Pixels = (uint32 *) ((uint8 *) BmpFile.Contents + BmpHeader->BitmapOffset);
	Result.Memory = Pixels;
	Result.Width = BmpHeader->Width;
	Result.Height = BmpHeader->Height;
	Result.AlignPercentage = TopDownAlignment(&Result,V2(AlignX,AlignY));
	Result.WidthHeightRatio = SafeRatio0((real32)Result.Width,(real32)Result.Height);



	int RedShift = __builtin_ffs(BmpHeader->RedMask) - 1; //Move it to instrinsics
	int GreenShift = __builtin_ffs(BmpHeader->GreenMask) - 1;
	int BlueShift = __builtin_ffs(BmpHeader->BlueMask) - 1;
	int AlphaShift = __builtin_ffs(AlphaMask) - 1;

	uint32 *SourceDst = Pixels;
	for (int32 Y = 0; Y < BmpHeader->Height; ++Y) {
		for (int32 X = 0; X < BmpHeader->Width; ++X) {

			uint32 C = *SourceDst;
			real32 R = (real32) ((C >> RedShift) & 0xFF);
			real32 G = (real32) ((C >> GreenShift) & 0xFF);
			real32 B = (real32) ((C >> BlueShift) & 0xFF);
			real32 A = (real32) ((C >> AlphaShift) & 0xFF);

			real32 AN = (A / 255.0f);
			R = R * AN;
			G = G * AN;
			B = B * AN;

			*SourceDst++ = (((uint32) (A + 0.5f) << 24) | ((uint32) (R + 0.5f) << 16) | ((uint32) (G + 0.5f) << 8)
					| ((uint32) (B + 0.5f) << 0));

			//*SourceDst++ = (( A << 24) | ( R<< 16) | ( G<< 8) | ( B << 0));

		}

	}
	int32 BytesPerPixel = BITMAP_BYTES_PER_PIXEL;
	Result.Pitch = Result.Width * BytesPerPixel;

#if 0
	//incase of bitmap bottum up
	Result.Memory = (uint8 *) Result.Memory + Result.Pitch * (Result.Height - 1);
	Result.Pitch = -Result.Pitch;
#endif

	return Result;
}

static loaded_bitmap LoadBmpTexture(game_memory *GameMemory, const char* BmpFileName) {
	loaded_bitmap Result = LoadBmpTexture(GameMemory,BmpFileName,0,0);
	Result.AlignPercentage = V2(0.5f,0.5f);
	return Result;
}

//TODO remove this TileSideInMeters thing
inline world_position ChunkPositionFromTilePosition(world *World, int32 AbsTileX, int32 AbsTileY, int32 AbsTileZ,
		v3 AdditionalOffset = V3(0, 0, 0)) {

	world_position BasePos = { };

	real32 TileSideInMeters = 1.4f;
	real32 TileDepthInMeters = 3.0f;
	v3 TileDim = V3(TileSideInMeters, TileSideInMeters, TileDepthInMeters);
	v3 Offset = Hadamard(TileDim, V3((real32) AbsTileX, (real32) AbsTileY, (real32) AbsTileZ));
	world_position Result = MapIntoChunkSpace(World, BasePos, AdditionalOffset + Offset);

	Assert(IsCanonical(World,Result.Offset_));
	return (Result);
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

internal add_low_entity_result AddGroundedEntity(game_state *GameState, entity_type Type, world_position P,
		sim_entity_collision_volume_group *Collision) {
	//world_position OffsetP = MapIntoChunkSpace(GameState->World,P, V3(0, 0, 0.5f * Dim.z));
	add_low_entity_result Entity = AddLowEntity(GameState, Type, P);
	Entity.Low->Sim.Collision = Collision;
	return Entity;
}

internal add_low_entity_result AddStandardRoom(game_state *GameState, uint32 AbsTileX, uint32 AbsTileY,
		uint32 AbsTileZ) {
	world_position P = ChunkPositionFromTilePosition(GameState->World, AbsTileX, AbsTileY, AbsTileZ);
	add_low_entity_result Entity = AddGroundedEntity(GameState, EntityType_Space, P, GameState->StandardRoomColl);
	AddFlags(&Entity.Low->Sim, EntityFlag_Traversable);

	return (Entity);
}

//or projecttile ??
internal add_low_entity_result AddSword(game_state *GameState) { //, int32 AbsTileX, int32 AbsTileY, int32 AbsTileZ) {
	add_low_entity_result Entity = AddLowEntity(GameState, EntityType_Sword, NullPosition());

	Entity.Low->Sim.Collision = GameState->SwordColl;

	//No collides on sword
	AddFlags(&Entity.Low->Sim, EntityFlag_Moveable);

	return Entity;

}

internal add_low_entity_result AddPlayer(game_state *GameState) {

	add_low_entity_result Result = AddGroundedEntity(GameState, EntityType_Player, GameState->CameraP,
														GameState->PlayerColl);
	low_entity *EntityLow = Result.Low;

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
	add_low_entity_result Result = AddGroundedEntity(GameState, EntityType_Wall, P, GameState->WallColl);

	AddFlags(&Result.Low->Sim, EntityFlag_Collides);

	return Result;

}

internal add_low_entity_result AddStair(game_state *GameState, int32 AbsTileX, int32 AbsTileY, int32 AbsTileZ) {

	world_position P = ChunkPositionFromTilePosition(GameState->World, AbsTileX, AbsTileY, AbsTileZ);
	add_low_entity_result Entity = AddGroundedEntity(GameState, EntityType_Stairwell, P, GameState->StairwellColl);

	Entity.Low->Sim.WalkableHeight = GameState->TypicalFloorHeight;
	Entity.Low->Sim.WalkableDim = Entity.Low->Sim.Collision->TotalVolume.Dim.xy;
	AddFlags(&Entity.Low->Sim, EntityFlag_Collides);

	return Entity;

}

internal add_low_entity_result AddMonster(game_state *GameState, int32 AbsTileX, int32 AbsTileY, int32 AbsTileZ) {

	world_position P = ChunkPositionFromTilePosition(GameState->World, AbsTileX, AbsTileY, AbsTileZ);
	add_low_entity_result Result = AddGroundedEntity(GameState, EntityType_Monster, P, GameState->MonsterColl);
	low_entity *EntityLow = Result.Low;

	EntityLow->Sim.HitPointMax = 100;
	EntityLow->Sim.HitPoints = EntityLow->Sim.HitPointMax;

	AddFlags(&EntityLow->Sim, EntityFlag_Moveable | EntityFlag_Collides);

	return Result;

}

internal add_low_entity_result AddFamiliar(game_state *GameState, int32 AbsTileX, int32 AbsTileY, int32 AbsTileZ) {
	world_position P = ChunkPositionFromTilePosition(GameState->World, AbsTileX, AbsTileY, AbsTileZ);
	add_low_entity_result Result = AddGroundedEntity(GameState, EntityType_Familiar, P, GameState->FamiliarColl);
	low_entity *EntityLow = Result.Low;

	AddFlags(&EntityLow->Sim, EntityFlag_Collides | EntityFlag_Moveable);
	return Result;

}

internal void DrawHitPoints(render_group *RenderGroup, sim_entity *Entity) {
	if (Entity->HitPointMax >= 1) {
		v2 HealthDim = { 1.5f, 0.2f };

		real32 hitPointPerc = (real32) Entity->HitPoints / (real32) Entity->HitPointMax;

		// between 0 and 1
		v2 HealthLeftDim = HealthDim;
		HealthLeftDim.x *= hitPointPerc;
		PushRect(RenderGroup, V3(-0.5f * (HealthDim.x - HealthLeftDim.x), -0.25f, 0.0f), HealthLeftDim,
					V4(1.0f, 0.0f, 0.0f, 1.0f), true);
		PushRect(RenderGroup, V3(0, -0.25f, 0.0f), HealthDim, V4(0.0f, 0.0f, 0.9f, 1.0f), false);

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

internal sim_entity_collision_volume_group * MakeSimpleGroundedCollision(game_state *GameState, real32 DimX,
		real32 DimY, real32 DimZ) {
	//TODO : Not in worldarena.
	sim_entity_collision_volume_group *CollGroup = PushStruct(&GameState->WorldArena,
																sim_entity_collision_volume_group);

	CollGroup->VolumeCount = 1;
	CollGroup->Volumes = PushArray(&GameState->WorldArena, 1, sim_entity_collision_volume);
	sim_entity_collision_volume *Volume = CollGroup->Volumes;
	Volume->OffsetP = V3(0, 0, 0.5f * DimZ);
	Volume->Dim = V3(DimX, DimY, DimZ);
	CollGroup->TotalVolume = *Volume;

	return CollGroup;

}

internal void MakeSphereNormalMap(loaded_bitmap *Bitmap, real32 Roughness) {
	real32 InvWidth = 1.0f / (Bitmap->Width - 1.0f);
	real32 InvHeight = 1.0f / (Bitmap->Height - 1.0f);

	uint8 *Row = (uint8 *) Bitmap->Memory;
	for (int32 Y = 0; Y < Bitmap->Height; ++Y) {
		uint32 *Pixel = (uint32 *) Row;
		for (int32 X = 0; X < Bitmap->Width; ++X) {
			v2 BitmapUV = { InvWidth * (real32) X, InvHeight * (real32) Y };

			// TODO: Actually generate sphere!!
			real32 Nx = 2.0f * BitmapUV.x - 1.0f;
			real32 Ny = 2.0f * BitmapUV.y - 1.0f;
			//real32 Nz = SquareRoot(1.0f - Minimum(1.0f, Square(Normal.x) + Square(Normal.y))); ;
			real32 RootTerm = 1.0f - Nx * Nx - Ny * Ny;
			v3 Normal = { 0, 0.707186f, 0.707186f }; // 1 / sqrt(1+1)
			real32 Nz = 0.0f;
			if (RootTerm >= 0.0f) {
				Nz = SquareRoot(RootTerm);
				Normal = V3(Nx, Ny, Nz);
			}

			v4 Color = { 255.0f * (0.5f * (Normal.x + 1.0f)), 255.0f * (0.5f * (Normal.y + 1.0f)), 255.0f
					* (0.5f * (Normal.z + 1.0f)), 255.0f * Roughness };

			*Pixel++ = (((uint32) (Color.a + 0.5f) << 24) | ((uint32) (Color.r + 0.5f) << 16)
					| ((uint32) (Color.g + 0.5f) << 8) | ((uint32) (Color.b + 0.5f) << 0));
		}

		Row += Bitmap->Pitch;
	}
}

internal void FillGroundChunk(transient_state *TranState, game_state *GameState, ground_buffer *GroundBuffer,
		world_position *ChunkP) {
#if 1
	temporary_memory GroundMemory = BeginTemporaryMemory(&TranState->TransientArena);
	loaded_bitmap *Buffer = &GroundBuffer->Bitmap;
	Buffer->AlignPercentage=V2(0.5f,0.5f);
	Buffer->WidthHeightRatio = 1.0f;
	render_group *GroundRenderGroup = AllocateRenderGroup(&TranState->TransientArena, MegaBytes(4),Buffer->Width,Buffer->Height);

	Clear(GroundRenderGroup, V4(1.0f, 0.0f, 1.0f, 1.0f));

	GroundBuffer->P = *ChunkP;

	real32 Width = GameState->World->ChunkDimInMeters.x;
	real32 Height = GameState->World->ChunkDimInMeters.y;
	v2 HalfDim = 0.5f*V2(Width, Height);
	//After ortographic stop multiplying
	HalfDim = 2.5f * HalfDim;

	int32 ChunkZ = ChunkP->ChunkZ;
	for (int32 ChunkOffsetX = -1; ChunkOffsetX <= 1; ++ChunkOffsetX) {
		for (int32 ChunkOffsetY = -1; ChunkOffsetY <= 1; ++ChunkOffsetY) {

			int32 ChunkX = ChunkP->ChunkX + ChunkOffsetX;
			int32 ChunkY = ChunkP->ChunkY + ChunkOffsetY;

			random_series Series = Seed(253 * ChunkX + 37 * ChunkY + 19 * ChunkZ);

			v2 Center = V2(ChunkOffsetX * Width, ChunkOffsetY * Height);

			for (uint32 Ind = 0; Ind < 60; Ind++) {
				loaded_bitmap * Stamp = 0;
				if (RandomChoice(&Series, 2)) {
					Stamp = GameState->Grass + RandomChoice(&Series, 2);
				} else {
					Stamp = GameState->Stone + RandomChoice(&Series, 4);
				}

				v2 P = Center +Hadamard(HalfDim, V2(RandomBilateral(&Series), RandomBilateral(&Series) ) );

				//PushBitmap(GroundRenderGroup, Stamp, V3(P, 0.0f),2.0f);


			}
			for (uint32 Ind = 0; Ind < 20; Ind++) {
				loaded_bitmap * Stamp = 0;

				Stamp = GameState->Tuft + RandomChoice(&Series, 3);

				v2 P = Center +Hadamard(HalfDim, V2(RandomBilateral(&Series), RandomBilateral(&Series) ) );

				//PushBitmap(GroundRenderGroup, Stamp, V3(P, 0.0f),1.0f);

			}
		}
	}

	RenderGroupToOutput(GroundRenderGroup, &GroundBuffer->Bitmap);
	EndTemporaryMemory(GroundMemory);
#endif
}

internal void ClearBitmap(loaded_bitmap *Bitmap) {
	int Width = Bitmap->Width;
	int Height = Bitmap->Height;
	int32 TotalMem = Width * Height * BITMAP_BYTES_PER_PIXEL;
	ZeroMem(TotalMem, Bitmap->Memory);
}

internal loaded_bitmap MakeEmptyBitmapBuffer(memory_arena *Arena, int32 Width, int32 Height, bool32 ClearToZero) {
	loaded_bitmap Result = { };
	Result.Width = Width;
	Result.Height = Height;
	Result.Pitch = Width * BITMAP_BYTES_PER_PIXEL;
	int32 TotalMem = Width * Height * BITMAP_BYTES_PER_PIXEL;
	Result.Memory = PushArray(Arena, TotalMem, uint8);
	//DrawRectangle(&Result, V2(0, 0), V2(Width, Height), 0.0f, 0.0f, 0.0f, true);
	if (ClearToZero) {
		ClearBitmap(&Result);
	}
	return Result;

}



internal void SetTopDownAlign(hero_bitmaps *Bitmaps, v2 Align) {
	Bitmaps->Head.AlignPercentage = TopDownAlignment(&Bitmaps->Head, Align);
	Bitmaps->Cape.AlignPercentage = TopDownAlignment(&Bitmaps->Cape, Align);
	Bitmaps->Torso.AlignPercentage = TopDownAlignment(&Bitmaps->Torso, Align);
}


game_memory *DebugGlobalMemory;
extern "C" GAME_UPDATE_AND_RENDER(GameUpdateAndRender) {

	DebugGlobalMemory = GameMemory;
	BEGIN_TIMED_BLOCK(GameUpdateAndRender);

	game_state *GameState = (game_state*) GameMemory->PermanentStorage;
	uint32 GroundBufferWidth = 256;
	uint32 GroundBufferHeight = 256;
	real32 PixelsToMeters = 1.0f / 42.0f;
	if (!GameMemory->IsInitialized) {

		//memory_arena WorldArena = { };
		//GameState->WorldArena = &WorldArena;
		InitializeArena(&GameState->WorldArena, GameMemory->PermanentStorageSize - sizeof(game_state),
						(uint8 *) GameMemory->PermanentStorage + sizeof(game_state));

		uint32 TilesPerWidth = 23;
		uint32 TilesPerHeight = 13;

		GameState->World = PushStruct(&GameState->WorldArena, world);
		world *World = GameState->World;

		GameState->TypicalFloorHeight = 3.0f;


		v3 ChunkDimInMeters = { PixelsToMeters * (real32) GroundBufferWidth, PixelsToMeters
				* (real32) GroundBufferHeight, GameState->TypicalFloorHeight };

		InitializeWorld(World, ChunkDimInMeters);
		//uint32 TileSideInPixels = 60;

		real32 TileSideInMeters = 1.4f;
		real32 TileDepthInMeters = 3.0f;
		AddLowEntity(GameState, EntityType_Null, NullPosition()); //TODO : Do we add Null pos to spatial map ?

		GameState->SwordColl = MakeSimpleGroundedCollision(GameState, 1.0f, 0.5f, 0.1f);
		GameState->StairwellColl = MakeSimpleGroundedCollision(GameState, TileSideInMeters, 2.0f * TileSideInMeters,
																1.1f * TileDepthInMeters);
		GameState->PlayerColl = MakeSimpleGroundedCollision(GameState, 1.0f, 0.5f, 1.2f);
		GameState->MonsterColl = MakeSimpleGroundedCollision(GameState, 1.0f, 0.5f, 0.5f);
		GameState->FamiliarColl = MakeSimpleGroundedCollision(GameState, 1.0f, 0.5f, 0.5f);
		GameState->WallColl = MakeSimpleGroundedCollision(GameState, TileSideInMeters, TileSideInMeters,
															TileDepthInMeters);
		GameState->StandardRoomColl = MakeSimpleGroundedCollision(GameState, TilesPerWidth * TileSideInMeters,
																	TilesPerHeight * TileSideInMeters,
																	0.9f * TileDepthInMeters);

		GameState->BackDrop = LoadBmpTexture(GameMemory, "data/test/game-background.bmp");
		GameState->MonsterHead = LoadBmpTexture(GameMemory, "data/test/test-head.bmp");
		GameState->Shadow = LoadBmpTexture(GameMemory, "data/test/test_hero_shadow.bmp",72,182);


		GameState->Tree = LoadBmpTexture(GameMemory, "data/test2/tree00.bmp",40,80);
		GameState->Sword = LoadBmpTexture(GameMemory, "data/test2/rock03.bmp",29,10);

		GameState->Stairs = LoadBmpTexture(GameMemory, "data/test2/stairs00.bmp",30,60);


		GameState->Grass[0] = LoadBmpTexture(GameMemory, "data/test2/grass00.bmp");
		GameState->Grass[1] = LoadBmpTexture(GameMemory, "data/test2/grass01.bmp");

		GameState->Stone[0] = LoadBmpTexture(GameMemory, "data/test2/ground00.bmp");
		GameState->Stone[1] = LoadBmpTexture(GameMemory, "data/test2/ground01.bmp");
		GameState->Stone[3] = LoadBmpTexture(GameMemory, "data/test2/ground02.bmp");
		GameState->Stone[4] = LoadBmpTexture(GameMemory, "data/test2/ground03.bmp");

		GameState->Tuft[0] = LoadBmpTexture(GameMemory, "data/test2/tuft00.bmp");
		GameState->Tuft[1] = LoadBmpTexture(GameMemory, "data/test2/tuft01.bmp");
		GameState->Tuft[2] = LoadBmpTexture(GameMemory, "data/test2/tuft02.bmp");

		hero_bitmaps *Bitmap;

		Bitmap = GameState->HeroBitmaps;
		Bitmap->Head = LoadBmpTexture(GameMemory, "data/test/test_hero_right_head.bmp");
		Bitmap->Cape = LoadBmpTexture(GameMemory, "data/test/test_hero_right_cape.bmp");
		Bitmap->Torso = LoadBmpTexture(GameMemory, "data/test/test_hero_right_torso.bmp");
		SetTopDownAlign(Bitmap, V2(72, 182));
		++Bitmap;

		Bitmap->Head = LoadBmpTexture(GameMemory, "data/test/test_hero_back_head.bmp");
		Bitmap->Cape = LoadBmpTexture(GameMemory, "data/test/test_hero_back_cape.bmp");
		Bitmap->Torso = LoadBmpTexture(GameMemory, "data/test/test_hero_back_torso.bmp");
		SetTopDownAlign(Bitmap, V2(72, 182));
		++Bitmap;

		Bitmap->Head = LoadBmpTexture(GameMemory, "data/test/test_hero_left_head.bmp");
		Bitmap->Cape = LoadBmpTexture(GameMemory, "data/test/test_hero_left_cape.bmp");
		Bitmap->Torso = LoadBmpTexture(GameMemory, "data/test/test_hero_left_torso.bmp");
		SetTopDownAlign(Bitmap, V2(72, 182));
		++Bitmap;

		Bitmap->Head = LoadBmpTexture(GameMemory, "data/test/test_hero_front_head.bmp");
		Bitmap->Cape = LoadBmpTexture(GameMemory, "data/test/test_hero_front_cape.bmp");
		Bitmap->Torso = LoadBmpTexture(GameMemory, "data/test/test_hero_front_torso.bmp");
		SetTopDownAlign(Bitmap, V2(72, 182));
		++Bitmap;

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

		random_series RandomSeries = Seed(1236);
		for (uint32 ScreenIndex = 0; ScreenIndex < 200; ++ScreenIndex) {

			bool CreatedZDoor = false;
			uint32 Randr;
			if (doorUp || doorDown) {
				Randr = RandomChoice(&RandomSeries, 2);
			} else {
				Randr = RandomChoice(&RandomSeries, 3);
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

			AddStandardRoom(GameState, ScreenX * TilesPerWidth + TilesPerWidth / 2,
							ScreenY * TilesPerHeight + TilesPerHeight / 2, AbsTileZ);

			for (uint32 TileX = 0; TileX < TilesPerWidth; ++TileX) {
				for (uint32 TileY = 0; TileY < TilesPerHeight; ++TileY) {

					uint32 AbsTileX = ScreenX * TilesPerWidth + TileX;
					uint32 AbsTileY = ScreenY * TilesPerHeight + TileY;

					bool32 DoorTile = false;
					if ((TileX == 0) && (TileY % 2 == 0) && (!doorLeft || TileY != (TilesPerHeight / 2))) {
						DoorTile = true;
					}

					if ((TileX == (TilesPerWidth - 1)) && (TileY % 2 == 0) && (!doorRight || (TileY != TilesPerHeight / 2))) {
						DoorTile = true;
					}

					if ((TileY == 0) && (TileX % 2 == 0) && (!doorBottom || TileX != (TilesPerWidth / 2))) {
						DoorTile = true;
					}

					if ((TileY == (TilesPerHeight - 1)) && (TileX % 2 == 0) && (!doorTop || (TileX != TilesPerWidth / 2))) {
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

	Assert(sizeof(transient_state) <= GameMemory->TransientStorageSize);
	transient_state *TranState = (transient_state*) GameMemory->TransientStorage;
	if (!TranState->IsInitialized) {
		InitializeArena(&TranState->TransientArena, GameMemory->TransientStorageSize - sizeof(transient_state),
						(uint8 *) GameMemory->TransientStorage + sizeof(transient_state));

		TranState->GroundBufferCount = 64;
		TranState->GroundBuffers = PushArray(&TranState->TransientArena, TranState->GroundBufferCount, ground_buffer);

		for (uint32 GroundBufferIndex = 0; GroundBufferIndex < TranState->GroundBufferCount; GroundBufferIndex++) {

			ground_buffer *GroundBuffer = TranState->GroundBuffers + GroundBufferIndex;
			GroundBuffer->Bitmap = MakeEmptyBitmapBuffer(&TranState->TransientArena, GroundBufferWidth,
															GroundBufferHeight, false); //Why not out of the for loop ?

			GroundBuffer->P = NullPosition();
		}

		GameState->TestDiffuse = MakeEmptyBitmapBuffer(&TranState->TransientArena, 256, 256, false);
		DrawRectangle(&GameState->TestDiffuse, V2(0, 0),
						V2i(GameState->TestDiffuse.Width, GameState->TestDiffuse.Height), V4(0.5f, 0.5f, 0.5f, 1.0f));

		GameState->TreeNormal = MakeEmptyBitmapBuffer(&TranState->TransientArena, 256, 256, false); //GameState->Tree.Width,
		//GameState->Tree.Height, false);
		MakeSphereNormalMap(&GameState->TreeNormal, 0.0f);

		TranState->EnvMapWidth = 512;
		TranState->EnvMapHeight = 256;
		for (uint32 MapIndex = 0; MapIndex < ArrayCount(TranState->EnvMaps); ++MapIndex) {
			environment_map *Map = TranState->EnvMaps + MapIndex;
			uint32 Width = TranState->EnvMapWidth;
			uint32 Height = TranState->EnvMapHeight;
			for (uint32 LODIndex = 0; LODIndex < ArrayCount(Map->LOD); ++LODIndex) {
				Map->LOD[LODIndex] = MakeEmptyBitmapBuffer(&TranState->TransientArena, Width, Height, false);
				Width >>= 1;
				Height >>= 1;
			}
		}

		TranState->IsInitialized = true;
	}

	world *World = GameState->World;

	//DrawTestGround(&GameState->GroundBuffer, GameState);

//playerpos
	controlled_player *ConPlayer = &GameState->ControlledPlayer;
	ConPlayer->ddP = V2(0.0f, 0.0f);
	ConPlayer->dZ = 0;
	if (GameInput->Controllers[0].Up.EndedDown) {
		ConPlayer->ddP.y = 1.0f;
	}
	if (GameInput->Controllers[0].Down.EndedDown) {
		ConPlayer->ddP.y = -1.0f;
	}
	if (GameInput->Controllers[0].Left.EndedDown) {
		ConPlayer->ddP.x = -1.0f;
	}
	if (GameInput->Controllers[0].Right.EndedDown) {
		ConPlayer->ddP.x = 1.0f;
	}
	if (GameInput->Controllers[0].Space.EndedDown) {
		ConPlayer->dZ = 3.0f;
	}
	ConPlayer->dSword = V2(0, 0);
#if 1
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

#else
	real32 ZoomRate = 0.0f;
	if (GameInput->Controllers[0].ActionUp.EndedDown) {
		ZoomRate = 1.0f;
	}
	if (GameInput->Controllers[0].ActionDown.EndedDown) {
		ZoomRate = -1.0f;
	}
	GameState->ZOffset += ZoomRate*GameInput->dtForFrame;
#endif
	//
	// NOTE: Render
	//
	temporary_memory RenderMemory = BeginTemporaryMemory(&TranState->TransientArena);

	loaded_bitmap DrawBuffer_ = { };
	loaded_bitmap *DrawBuffer = &DrawBuffer_;
	DrawBuffer->Width = BackBuffer->Width;
	DrawBuffer->Height = BackBuffer->Height;
	DrawBuffer->Pitch = BackBuffer->Pitch;
	DrawBuffer->Memory = BackBuffer->Memory;

	// TODO(casey): Decide what our pushbuffer size is!
	render_group *RenderGroup = AllocateRenderGroup(&TranState->TransientArena, MegaBytes(4), DrawBuffer->Width, DrawBuffer->Height);


	real32 dt = GameInput->dtForFrame;
	//v2 ScreenCenter = { 0.5f * (real32) BackBuffer->Width, 0.5f * (real32) BackBuffer->Height };

	Clear(RenderGroup, V4(0.7f, 0.7f, 0.7, 1.0f));
	//DrawRectangle(DrawBuffer, V2(0.0f, 0.0f), V2((real32) BackBuffer->Width, (real32) BackBuffer->Height), 0.7f, 0.7f,
	//				0.7f);

	rectangle2 ScreenBounds = GetCameraRectangleAtTarget(RenderGroup);
	rectangle3 CameraBoundsInMeters = RectMinMax(V3(ScreenBounds.Min,0.0f), V3(ScreenBounds.Max, 0.0f));

	CameraBoundsInMeters.Min.z = -3.0f * GameState->TypicalFloorHeight;
	CameraBoundsInMeters.Max.z = 1.0f * GameState->TypicalFloorHeight;

	for (uint32 GroundBufferIndex = 0; GroundBufferIndex < TranState->GroundBufferCount; GroundBufferIndex++) {
		ground_buffer *GroundBuffer = TranState->GroundBuffers + GroundBufferIndex;

		if (IsValid(GroundBuffer->P)) {
			loaded_bitmap* Bitmap = &GroundBuffer->Bitmap;
			v3 Delta = Subtract(GameState->World, &GroundBuffer->P, &GameState->CameraP);
			if ((Delta.z >= -1.0f) && (Delta.z < 1.0f) ) {
				Bitmap->AlignPercentage = V2(0.5f,0.5f);//TopDownAlignment(Bitmap,0.5f*V2(Bitmap->Width ,Bitmap->Height));
				render_basis *Basis = PushStruct(&TranState->TransientArena,render_basis );
				RenderGroup->DefaultBasis = Basis;
				Basis->P = Delta ;//+ V3(0,0,GameState->ZOffset);
				float GroundSideInMeters = World->ChunkDimInMeters.x;
				PushBitmap(RenderGroup, Bitmap, V3(0, 0, 0), GroundSideInMeters);
#if 0
				PushRect(RenderGroup,V3(0,0,0), V2(GroundSideInMeters,GroundSideInMeters),V4(1.0f,1.0f,0.0f,1.0f),false);
#endif
			}
		}
	}

	{

		world_position MinChunkP = MapIntoChunkSpace(World, GameState->CameraP, GetMinCorner(CameraBoundsInMeters));
		world_position MaxChunkP = MapIntoChunkSpace(World, GameState->CameraP, GetMaxCorner(CameraBoundsInMeters));

		for (int32 ChunkZ = MinChunkP.ChunkZ; ChunkZ <= MaxChunkP.ChunkZ; ++ChunkZ) {
			for (int32 ChunkY = MinChunkP.ChunkY; ChunkY <= MaxChunkP.ChunkY; ++ChunkY) {
				for (int32 ChunkX = MinChunkP.ChunkX; ChunkX <= MaxChunkP.ChunkX; ++ChunkX) {
					//world_chunk *Chunk = GetWorldChunk(World, ChunkX, ChunkY, ChunkZ);
					//if (Chunk) {
					world_position ChunkCenterP = CenteredChunkPoint(ChunkX, ChunkY, ChunkZ);

					v3 RelP = Subtract(World, &ChunkCenterP, &GameState->CameraP);

					ground_buffer *FurthestBuffer = 0;
					real32 FurthestBufferLengthSq = 0.0f;

					for (uint32 GroundBufferIndex = 0; GroundBufferIndex < TranState->GroundBufferCount;
							++GroundBufferIndex) {
						ground_buffer *GroundBuffer = TranState->GroundBuffers + GroundBufferIndex;
						if (AreInSameChunk(World, &ChunkCenterP, &GroundBuffer->P)) {

							FurthestBuffer = 0;
							break;
						} else if (IsValid(GroundBuffer->P)) {

							v3 RelP = Subtract(World, &GroundBuffer->P, &GameState->CameraP);
							real32 DistanceFromCamera = LengthSq(RelP.xy);
							if (DistanceFromCamera > FurthestBufferLengthSq) {
								FurthestBufferLengthSq = DistanceFromCamera;
								FurthestBuffer = GroundBuffer;
							}

						} else {
							FurthestBufferLengthSq = Real32Maximum;
							FurthestBuffer = GroundBuffer;
						}

					}

					if (FurthestBuffer) {
						//printf("Groundbuffer TO FILL in Chunk %d:%d \n", ChunkCenterP.ChunkX, ChunkCenterP.ChunkY);
						FillGroundChunk(TranState, GameState, FurthestBuffer, &ChunkCenterP);
					}
					//loaded_bitmap GroundBitmap = TranState->GroundBitmapTemplate;
					//GroundBitmap.Memory = EmptyBuffer->Memory;
					//printf("Groundbuffer DRAW Chunk %d:%d \n",EmptyBuffer->P.ChunkX,EmptyBuffer->P.ChunkY);

					v2 ScreenDim = World->ChunkDimInMeters.xy;
					//}
				}
			}
		}
	}

	v3 SimBoundsExpansion = V3(15.0f, 15.0f, 15.0f);
	rectangle3 SimBounds = AddRadiusToRectangle(CameraBoundsInMeters, SimBoundsExpansion);

	temporary_memory SimMemory = BeginTemporaryMemory(&TranState->TransientArena);
	world_position SimCenterP = GameState->CameraP;
	sim_region *SimRegion = BeginSim(&TranState->TransientArena, GameState, GameState->World, SimCenterP,
										SimBounds, dt);

	//printf("PlayerPos: %d,%d - %.02f,%.02f\n", GameState->PlayerP.AbsTileX,GameState->PlayerP.AbsTileY,GameState->PlayerP.OffsetX,GameState->PlayerP.OffsetY);
	v3 CameraPosition = Subtract(GameState->World,&GameState->CameraP, &SimCenterP);

	render_basis *Basis = PushStruct(&TranState->TransientArena, render_basis);
	Basis->P = V3(0.0f,0.0f,0.0f);
	RenderGroup->DefaultBasis = Basis;

	//printf("ScreenBounds %.2f X, %.2f Y\n",GetDim(ScreenBounds).x,GetDim(ScreenBounds).y);
	PushRect(RenderGroup,V3(0.0f,0.0f,0.0f), GetDim(ScreenBounds), V4(1.0f,1.0f,0.0f,1),false);
	//PushRect(RenderGroup,V3(0.0f,0.0f,0.0f), GetDim(CameraBoundsInMeters).xy, V4(1.0f,1.0f,1.0f,1),false);
	PushRect(RenderGroup,V3(0.0f,0.0f,0.0f), GetDim(SimBounds).xy, V4(0.0f,1.0f,0.0f,1),false);
	PushRect(RenderGroup,V3(0.0f,0.0f,0.0f), GetDim(SimRegion->Bounds).xy, V4(1.0f,0.0f,1.0f,1),false);

	sim_entity *Entity = SimRegion->Entities;
	for (uint32 EntityIndex = 0; EntityIndex < SimRegion->EntityCount; ++EntityIndex, Entity++) {
		if (Entity->Updateable) {

			real32 ShadowAlpha = 1.0f - 0.5f * Entity->P.z;
			if (ShadowAlpha < 0) {
				ShadowAlpha = 0.0f;
			}

			hero_bitmaps *HeroBitmaps = &GameState->HeroBitmaps[Entity->FacingDirection];
			move_spec MoveSpec = DefaultMoveSpec();
			v3 ddP = { };

			render_basis *Basis = PushStruct(&TranState->TransientArena, render_basis);
			RenderGroup->DefaultBasis = Basis;

			v3 CameraRelativeGroundP = GetEntityGroundPoint(Entity) - CameraPosition;

			real32 FadeTopEndZ = 0.95f * GameState->TypicalFloorHeight ;
			real32 FadeTopStartZ = 0.25f * GameState->TypicalFloorHeight;
			real32 FadeBottomStartZ = -2.0f * GameState->TypicalFloorHeight;
			real32 FadeBottomEndZ = -2.25f * GameState->TypicalFloorHeight;


			RenderGroup->GlobalAlpha = 1.0f;
			//printf("CameraRelativeP.z %.02f\n" , CameraRelativeGroundP.z) ;
			if (CameraRelativeGroundP.z > FadeTopStartZ) {
				RenderGroup->GlobalAlpha = Clamp01MapToRange(FadeTopEndZ, CameraRelativeGroundP.z, FadeTopStartZ);
				//printf("Fading TOP %.02f\n" , CameraRelativeGroundP.z) ;
			} else if (CameraRelativeGroundP.z < FadeBottomStartZ) {
				RenderGroup->GlobalAlpha = Clamp01MapToRange(FadeBottomEndZ, CameraRelativeGroundP.z, FadeBottomEndZ);
				//printf("Fading BOTTOM %.02f\n" , CameraRelativeGroundP.z) ;
			}
			switch (Entity->Type) {

				case EntityType_Player: {

					//look up with enity the controllerPlayer, but we have only 1 curren tly!
					controlled_player *ConPlayer = &GameState->ControlledPlayer;
					if (ConPlayer->dZ != 0.0f) {
						Entity->dP.z = ConPlayer->dZ;
					}

					MoveSpec.UnitMaxAccelVector = true;
					MoveSpec.Acceleration = 100.0f;
					MoveSpec.Drag = 8.0f;
					ddP = V3(ConPlayer->ddP, 0);

					if ((ConPlayer->dSword.x != 0.0f) || (ConPlayer->dSword.y != 0.0f)) {
						sim_entity *Sword = Entity->Sword.Ptr;
						if (Sword && IsSet(Sword, EntityFlag_Nonspatial)) {
							Sword->DistanceLimit = 8.0f;
							MakeEntitySpatial(Sword, Entity->P, V3(ConPlayer->dSword * 20.0f, 0));
							AddCollisionRule(GameState, Sword->StorageIndex, Entity->StorageIndex, false);
						}

					}

					PushBitmap(RenderGroup, &GameState->Shadow, V3(0, 0, 0), 0.25f, V4(1, 1, 1, ShadowAlpha));
					PushBitmap(RenderGroup, &HeroBitmaps->Torso, V3(0, 0, 0),3.0f);
					PushBitmap(RenderGroup, &HeroBitmaps->Cape, V3(0, 0, 0),3.0f);
					PushBitmap(RenderGroup, &HeroBitmaps->Head, V3(0, 0, 0),3.0f);

					DrawHitPoints(RenderGroup, Entity);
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
					PushBitmap(RenderGroup, &GameState->Shadow, V3(0, 0, 0),0.25f,
								V4(1, 1, 1, (0.5f * ShadowAlpha) + 0.2f * tSin));
					PushBitmap(RenderGroup, &HeroBitmaps->Head, V3(0, 0, 0.25f * tSin), 2.0f);

					break;
				}
				case EntityType_Monster: {

					PushBitmap(RenderGroup, &GameState->Shadow, V3(0, 0, 0), 0.25f,V4(1, 1, 1, ShadowAlpha));
					PushBitmap(RenderGroup, &HeroBitmaps->Torso, V3(0, 0, 0), 2.4f);
					DrawHitPoints(RenderGroup, Entity);
					break;
				}
				case EntityType_Wall: {
					PushBitmap(RenderGroup, &GameState->Tree, V3(0, 0, 0),2.5f);
					break;
				}
				case EntityType_Stairwell: {
					PushRect(RenderGroup, V3(0, 0, Entity->WalkableHeight), Entity->WalkableDim,
								V4(1.0f, 0.5f, 0.0f, 1), true);

					PushBitmap(RenderGroup, &GameState->Stairs, V3(0, 0, 0),3.0f);
					PushRect(RenderGroup, V3(0, 0, 0), Entity->WalkableDim, V4(0, 0, 1, 1), false);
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

					PushBitmap(RenderGroup, &GameState->Shadow, V3(0, 0, 0), 0.25f ,v4 { 0, 0, 0, ShadowAlpha });
					PushBitmap(RenderGroup, &GameState->Sword, V3(0, 0, 0), 0.5f,v4 { 0, 0, 0, 1 });
					break;
				}
				case EntityType_Space: {
					for (uint32 VolumeIndex = 0; VolumeIndex < Entity->Collision->VolumeCount; ++VolumeIndex) {
						sim_entity_collision_volume *Volume = Entity->Collision->Volumes + VolumeIndex;
						//PushRect(RenderGroup, Volume->OffsetP - V3(0, 0, 0.5f * Volume->Dim.z), Volume->Dim.xy,
						//			V4(0, 0.5f, 1.0f, 1), false);
					}
				}
					break;

			}
			if (!IsSet(Entity, EntityFlag_Nonspatial) && (IsSet(Entity, EntityFlag_Moveable))) {
				MoveEntity(GameState, SimRegion, Entity, GameInput->dtForFrame, &MoveSpec, ddP);
			}

			Basis->P = GetEntityGroundPoint(Entity) ;// + V3(0,0, GameState->ZOffset);


#if 0
			v2 PlayerLeftTop = {PlayerGroundPointX - 0.5f*MetersToPixels*LowEntity->Width,
				PlayerGroundPointY - 0.5f*MetersToPixels*LowEntity->Height};
			v2 EntityWidthHeight = {LowEntity->Width, LowEntity->Height};
			DrawRectangle(Buffer, PlayerLeftTop, PlayerLeftTop + 0.9f*MetersToPixels*EntityWidthHeight,
					1.0f, 1.0f, 0.0f);
#endif
		}

	}


#if 0
	v3 MapColor[] = { {1, 0, 0}, {0, 1, 0}, {0, 0, 1},};
	int32 CheckerWidth = 16;
	int32 CheckerHeight = 16;
	for (uint32 MapIndex = 0; MapIndex < ArrayCount(TranState->EnvMaps); ++MapIndex) {
		environment_map *Map = TranState->EnvMaps + MapIndex;
		loaded_bitmap *LOD = Map->LOD + 0;
		bool32 RowCheckerOn = false;
		for (int32 Y = 0; Y < LOD->Height; Y += CheckerHeight) {
			bool32 CheckerOn = RowCheckerOn;
			for (int32 X = 0; X < LOD->Width; X += CheckerWidth) {
				v4 Color = CheckerOn ? ToV4(MapColor[MapIndex], 1.0f) : V4(0, 0, 0, 1);
				v2 MinP = V2i(X, Y);
				v2 MaxP = MinP + V2i(CheckerWidth, CheckerHeight);
				DrawRectangle(LOD, MinP, MaxP, Color);
				CheckerOn = !CheckerOn;
			}
			RowCheckerOn = !RowCheckerOn;
		}

	}
	TranState->EnvMaps[0].Pz = -2.0f;
	TranState->EnvMaps[1].Pz = 0.0f;
	TranState->EnvMaps[2].Pz = 2.0f;

	GameState->Time += GameInput->dtForFrame;
	real32 Angle = 0.5f * GameState->Time;
	real32 Disp = 0.0f;					//10.0f * (20.0f *Cos(Angle));
	v2 Origin = ScreenCenter + V2(Disp, 0.0f);
	v2 XAxis = 250.0f * V2(Cos(Angle), Sin(Angle));
	v2 YAxis = Perp(XAxis);
	//v2 XAxis = {300.0f ,0.0f};
	//v2 YAxis = {0.0f, 300.0f};
	//v2 YAxis = 100.0f* V2(-Sin(Angle)*2,Cos(Angle)*0.5f);
	PushCoords(RenderGroup, Origin, XAxis, YAxis, V4(1.0f, 1.0f, 1.0f, 1.0f), &GameState->TestDiffuse,
			&GameState->TreeNormal, &TranState->EnvMaps[2], &TranState->EnvMaps[1], &TranState->EnvMaps[0]);

	v2 MapP = {0.0f, 0.0f};
	for (uint32 MapIndex = 0; MapIndex < ArrayCount(TranState->EnvMaps); ++MapIndex) {
		environment_map *Map = TranState->EnvMaps + MapIndex;
		loaded_bitmap *LOD = Map->LOD + 0;

		XAxis = 0.5f * V2((real32) LOD->Width, 0.0f);
		YAxis = 0.5f * V2(0.0f, (real32) LOD->Height);

		PushCoords(RenderGroup, MapP, XAxis, YAxis, V4(1.0f, 1.0f, 1.0f, 1.0f), LOD, 0, 0, 0, 0);
		MapP += YAxis + V2(0.0f, 6.0f);
	}

#endif
	RenderGroupToOutput(RenderGroup, DrawBuffer);

	EndSim(SimRegion, GameState);
	EndTemporaryMemory(SimMemory);
	EndTemporaryMemory(RenderMemory);

	CheckArena(&GameState->WorldArena);
	CheckArena(&TranState->TransientArena);

	END_TIMED_BLOCK(GameUpdateAndRender);
}

