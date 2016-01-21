/*
 * GameWorld.h
 *
 *  Created on: Jul 30, 2015
 *      Author: jvanbro
 */

#ifndef GAMEWORLD_H_
#define GAMEWORLD_H_

/*
 * TODO PROJECT:
 *  - FIND a GAME /THEME
 *  - Split out project to linux specific project and shared lib project. each has it own deliverable
 *  - have decent compiler / header /cpp separation or Unity build ?
 *
 *
 * TODO List :
 * 	- Metagame / save game
 * 	- Implement multiple sim regions
 * 		- Per-Entity clocking
 * 		- Sim region merging for multiple players ?
 *
 *  - Collision detection
 *  	- Entry/Exit
 *  	- Robustness / shape definition
 *
 * 	- AI
 * 		- Pathfinding
 * 		- AI "storage" ?
 * 	- Map display
 *
 * 	- z!
 *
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
#include <cfloat>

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

#define Real32Maximum FLT_MAX


#define Pi32 3.14159265359f

#include "GameWorld_intrinsics.h"
#include "GameWorld_math.h"
#include "GameWorld_world.h"
#include "GameWorld_sim_region.h"
#include "GameWorld_entity.h"
#include "GameWorld_random.h"
#include "GameWorld_render_group.h"


#define KiloBytes(Value) ((Value) * 1024)
#define MegaBytes(Value) (KiloBytes(Value) * 1024)
#define GigaBytes(Value) (MegaBytes(Value) * 1024)
#define TeraBytes(Value) (GigaBytes(Value) * 1024)


#define Minimum(A,B) (A < B ? A :B)
#define Maximum(A,B) (A > B ? A :B)

#define ArrayCount(Array) (sizeof(Array) / sizeof(Array[0]))

#if DEBUG_CODE
#define Assert(Test) if (!(Test)) {*(int *)0 = 0;}
#define InvalidCodePath Assert(!"InvalidCodePath")
#define InvalidDefaultCase default: {InvalidCodePath;} break


#else
#define Assert(Test) if (!(Test)) {*(int *)0 = 0;}
#define InvalidCodePath Assert(!"InvalidCodePath")
#define InvalidDefaultCase default: {InvalidCodePath;} break
#endif


enum  {
	DebugCycleCounter_GameUpdateAndRender,
	DebugCycleCounter_RenderGroupToOutput,
	DebugCycleCounter_DrawRectangleSlowly,
	DebugCycleCounter_ProcessPixel,
	DebugCycleCounter_DrawRectangleQuickly,
	DebugCycleCounter_Count,
};

struct debug_cycle_counter {
	uint64 CycleCount;
	uint64 HitCount;
};

#if defined(__i386__)

static __inline__ unsigned long long rdtsc(void)
{
    unsigned long long int x;
    __asm__ volatile (".byte 0x0f, 0x31" : "=A" (x));
    return x;
}

#elif defined(__x86_64__)

static __inline__ unsigned long long rdtsc(void)
{
    unsigned hi, lo;
    __asm__ __volatile__ ("rdtsc" : "=a"(lo), "=d"(hi));
    return ( (unsigned long long)lo)|( ((unsigned long long)hi)<<32 );
}

#endif

extern struct game_memory *DebugGlobalMemory ;

#define BEGIN_TIMED_BLOCK(ID) uint64 StartCycleCount##ID = rdtsc();
#define END_TIMED_BLOCK(ID) DebugGlobalMemory->Counter[DebugCycleCounter_##ID].CycleCount += rdtsc() - StartCycleCount##ID; DebugGlobalMemory->Counter[DebugCycleCounter_##ID].HitCount++;
#define END_TIMED_BLOCK_COUNTED(ID,Count) DebugGlobalMemory->Counter[DebugCycleCounter_##ID].CycleCount += rdtsc() - StartCycleCount##ID; DebugGlobalMemory->Counter[DebugCycleCounter_##ID].HitCount += Count;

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

	int32 TempCount;
};


struct temporary_memory {
	memory_arena *Arena;
	uint32 Used;
};

internal void InitializeArena(memory_arena *Arena, size_t Size, uint8* BaseStorage) {
	Arena->Size = Size;
	Arena->Base = BaseStorage;
	Arena->Used = 0;
	Arena->TempCount = 0;
}

#define PushArray(Arena,Count,type) ((type*) PushStruct_(Arena, sizeof(type) * Count))
#define PushStruct(Arena,type) ((type*) PushStruct_(Arena, sizeof(type)))
#define PushSize(Arena,Size) PushStruct_(Arena, Size)

inline void * PushStruct_(memory_arena *Arena, size_t size) {

	Assert(Arena->Used + size <= Arena->Size);
	void* Result = Arena->Base + Arena->Used;
	Arena->Used += size;
	return Result;
};

inline temporary_memory BeginTemporaryMemory(memory_arena *Arena) {
	temporary_memory Result;

	Result.Arena = Arena;
	Result.Used = Arena->Used;
	Arena->TempCount++;
	return Result;
}

inline void EndTemporaryMemory(temporary_memory TempMem) {

	memory_arena *Arena = TempMem.Arena;
	Assert(Arena->Used >= TempMem.Used);
	Assert(Arena->TempCount >0);
	Arena->Used = TempMem.Used;

	Arena->TempCount--;

}

inline void CheckArena(memory_arena *Arena) {
	Assert(Arena->TempCount ==0);
}

#define ZeroStruct(Instance) ZeroMem(sizeof(Instance), &(Instance))

inline void ZeroMem(size_t Size, void *Ptr) {
	memset(Ptr, 0, Size);
}

#define BITMAP_BYTES_PER_PIXEL 4



struct hero_bitmaps {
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



struct controlled_player {
	uint32 EntityIndex;
	v2 ddP;
	v2 dSword;
	real32 dZ;
};
enum pairwise_collision_rule_flag {
	PairCollisionFlag_ShouldCollide = 0x1, PairCollisionFlag_Temporary = 0x2,
};

struct pairwise_collision_rule {
	bool32 CanCollide;
	uint32 StorageIndexA;
	uint32 StorageIndexB;

	pairwise_collision_rule *NextInHash;
};

struct ground_buffer {
	world_position P;
	loaded_bitmap Bitmap;
};

struct transient_state {
	memory_arena TransientArena;
	uint32 GroundBufferCount;
	ground_buffer *GroundBuffers;

	bool32 IsInitialized;

	uint32 EnvMapWidth;
	uint32 EnvMapHeight;
	// NOTE(casey): 0 is bottom, 1 is middle, 2 is top
	environment_map EnvMaps[3];
};

struct game_state {


	memory_arena WorldArena;
	world *World;

	real32 TypicalFloorHeight;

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
	loaded_bitmap TreeNormal;
	loaded_bitmap Stairs;
	loaded_bitmap Sword;

	loaded_bitmap Grass[2];
	loaded_bitmap Stone[4];
	loaded_bitmap Tuft[3];

	loaded_bitmap TestDiffuse;

	pairwise_collision_rule *CollisionRuleHash[256];
	pairwise_collision_rule *FirstFreeCollisionRule;

	sim_entity_collision_volume_group *SwordColl;
	sim_entity_collision_volume_group *StairwellColl;
	sim_entity_collision_volume_group *PlayerColl;
	sim_entity_collision_volume_group *WallColl;
	sim_entity_collision_volume_group *MonsterColl;
	sim_entity_collision_volume_group *FamiliarColl;
	sim_entity_collision_volume_group *StandardRoomColl;

	real32 Time;
	//real32 ZOffset;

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

	debug_cycle_counter Counter[DebugCycleCounter_Count];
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
