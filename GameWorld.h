/*
 * GameWorld.h
 *
 *  Created on: Jul 30, 2015
 *      Author: jvanbro
 */

#ifndef GAMEWORLD_H_
#define GAMEWORLD_H_


/*
 * TODO List :
 * 	- Metagame / save game
 * 	- Implement multiple sim regions
 * 		- Per-Entity clocking
 * 		- Sim region merging for multiple players ?
 *
 *  - Collision detaection
 *  	- Entry/Exit
 *  	- Robustness / shape definition
 *
 * 	- AI
 * 		- Pathfinding
 * 		- AI "storage" ?
 * 	- Map display
 *
 * 	- Z!
 * 		- Cleanup things by using v3
 * 		- How to get up and down
 * 	- Rudimentary world gen
 * 		- Placement of background things
 * 		- Connectivity
 *
 * 	- Animation : Should probably lead into rendering
 * 		- Skeletal animation
 * 		- particle systems
 * 	- Rendering
 * 	- AUDIO
 * 	- Debug Code
 * 		- logging /performance
 *
 *
 * 	-> GAME
 * 		- Entity System
 * 		- World generation
 *
 */

#include <stdint.h>
#include <stddef.h>
#include <string.h>

#define internal static
#define local_persist static
#define global_variable static

typedef uint8_t uint8;
typedef uint16_t uint16;
typedef uint32_t uint32;
typedef uint64_t uint64;

typedef int8_t int8;
typedef int16_t int16;
typedef int32_t int32;
typedef int64_t int64;
typedef float real32;
typedef double real64;
typedef int32 bool32;

#define Pi32 3.14159265359f

#include "GameWorld_intrinsics.h"
#include "GameWorld_math.h"
#include "GameWorld_world.h"
#include "GameWorld_sim_region.h"
#include "GameWorld_entity.h"

#define Minimum(A,B) (A < B ? A :B)
#define Maximum(A,B) (A > B ? A :B)

#define ArrayCount(Array) (sizeof(Array) / sizeof(Array[0]))

#if DEBUG
#define Assert(Test) if (!(Test)) {*(int *)0 = 0;}
#define InvalidCodePath Assert(1!=0)
#else
#define Assert(Test) (void (0))
#define InvalidCodePath
#endif



struct debug_read_result {
	uint32 ContentSize;
	void* Contents;
};
#define DEBUG_READ_ENTIRE_FILE(name) debug_read_result name(const char* FileName)
typedef DEBUG_READ_ENTIRE_FILE(debug_platform_read_entire_file);

//void* DebugReadEntireFile(const char* FileName) ;
#define DEBUG_FREE_FILE_MEMORY(name) void name(void* Memory)
typedef DEBUG_FREE_FILE_MEMORY(debug_platform_free_file_memory);
//void DebugFreeFileMemory(void* Memory) ;

struct game_offscreen_buffer {
	void* Memory;
	uint32 Width;
	uint32 Height;
	uint32 Pitch;
};

struct game_button_state {
	int HalfTransitionCount; // THis is for if we have keyboard ramming in 1 frame presses,released,pressed,releasedin 1 frame!!
	bool EndedDown;
};

struct game_controller_input {
	bool isAnalog;

	game_button_state Up;
	game_button_state Down;
	game_button_state Left;
	game_button_state Right;

	game_button_state ActionUp;
	game_button_state ActionDown;
	game_button_state ActionLeft;
	game_button_state ActionRight;
	game_button_state Space;

};

struct game_input {
	real32 dtForFrame;
	game_controller_input Controllers[5];

};

struct memory_arena {

	uint32 Used;
	size_t Size;
	uint8* Base;
};

#define PushArray(Arena,Count,type) ((type*) PushStruct_(Arena, sizeof(type) * Count))
#define PushStruct(Arena,type) ((type*) PushStruct_(Arena, sizeof(type)))

inline void * PushStruct_(memory_arena *Arena, size_t size) {

	Assert(Arena->Used + size <= Arena->Size);
	void* Result = Arena->Base + Arena->Used;
	Arena->Used += size;
	return Result;
};

#define ZeroStruct(Instance) ZeroMem(sizeof(Instance), &(Instance))

inline void ZeroMem(size_t Size, void *Ptr) {
	memset(Ptr,0,Size);
}

struct loaded_bitmap {
	int32 Width;
	int32 Height;
	uint32* Pixels;
};

struct hero_bitmaps {
	v2 Align;
	loaded_bitmap Head;
	loaded_bitmap Cape;
	loaded_bitmap Torso;
};

struct move_spec {
	bool32 UnitMaxAccelVector;
	real32 Acceleration;
	real32 Drag;
};


struct low_entity {
	world_position P;
	sim_entity Sim;
};


struct entity_visible_piece {
	loaded_bitmap *Bitmap;
	v2 Offset;
	real32 OffsetZ;
	real32 R;
	real32 G;
	real32 B;
	real32 A;
	v2 Dim;
	bool32 Filled;
	real32 EntityZC;
};

struct controlled_player
{
	uint32 EntityIndex;
	v2 ddP;
	v2 dSword;
	real32 dZ;
};
enum pairwise_collision_rule_flag
{
    PairCollisionFlag_ShouldCollide = 0x1,
    PairCollisionFlag_Temporary = 0x2,
};

struct pairwise_collision_rule
{
    bool32 ShouldCollide;
    uint32 StorageIndexA;
    uint32 StorageIndexB;

    pairwise_collision_rule *NextInHash;
};

struct game_state {

	memory_arena WorldArena;
	world *World;

	real32 MetersToPixels;

	controlled_player ControlledPlayer; //multuiple or single?

	//entity Player; // Multiple players? Monsters ?
	uint32 CameraFollowingEntityIndex;

	uint32 LowEntityCount;
	low_entity LowEntities[100000];

	world_position CameraP;

	loaded_bitmap BackDrop;
	hero_bitmaps HeroBitmaps[4];

	loaded_bitmap MonsterHead;
	loaded_bitmap Shadow;
	loaded_bitmap Tree;
	loaded_bitmap Stairs;
	loaded_bitmap Sword;

    pairwise_collision_rule *CollisionRuleHash[256];
    pairwise_collision_rule *FirstFreeCollisionRule;
};

struct entity_visible_piece_group {
	game_state *GameState;
	uint32 Count;
	entity_visible_piece Pieces[8];
};

struct game_memory {
	bool IsInitialized;
	//todo: get functions defined in main TestGame to here pointers
	uint64 PermanentStorageSize;
	void* PermanentStorage;

	uint64 TransientStorageSize;
	void* TransientStorage;

	debug_platform_read_entire_file *DebugReadEntireFile;
	debug_platform_free_file_memory *DebugFreeFileMemory;

};

internal low_entity* GetLowEntity(game_state *GameState, uint32 Index) {

	low_entity *Result = 0;
	if ((Index > 0) && (Index < GameState->LowEntityCount)) {
		Result = GameState->LowEntities + Index;
	}
	return Result;
}

internal void AddCollisionRule(game_state *GameState, uint32 StorageIndexA, uint32 StorageIndexB, bool32 ShouldCollide);
internal void ClearCollisionRulesFor(game_state *GameState, uint32 StorageIndex);

#define GAME_UPDATE_AND_RENDER(name) void name(game_offscreen_buffer *BackBuffer,game_memory *GameMemory,game_input *GameInput)
typedef GAME_UPDATE_AND_RENDER(game_update_and_render);

#endif /* GAMEWORLD_H_ */
