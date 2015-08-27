/*
 * GameWorld.h
 *
 *  Created on: Jul 30, 2015
 *      Author: jvanbro
 */


#ifndef GAMEWORLD_H_
#define GAMEWORLD_H_

#include <stdint.h>
#include <stddef.h>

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

#include "GameWorld_intrinsics.h"
#include "GameWorld_math.h"
#include "GameWorld_tiles.h"

#define Minimum(A,B) (A < B ? A :B)
#define Maximum(A,B) (A > B ? A :B)
//#if DEBUG
//	#define Assert(Test) (if (!Test) {*0 = 0})
//#else
	#define Assert(Test) (void (0))
//#endif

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

struct game_button_state
{
	int HalfTransitionCount; // THis is for if we have keyboard ramming in 1 frame presses,released,pressed,releasedin 1 frame!!
	bool EndedDown;
};

struct game_controller_input {
	bool isAnalog;

	game_button_state Up;
	game_button_state Down;
	game_button_state Left;
	game_button_state Right;

};

struct game_input {
	real32 dtForFrame;
	game_controller_input Controllers[5];

};


struct world {
	tile_map *TileMap;
};


struct memory_arena {

	uint32 Used;
	size_t Size;
	uint8* Base;
};



#define PushArray(Arena,Count,type) ((type*) PushStruct_(Arena, sizeof(type) * Count))
#define PushStruct(Arena,type) ((type*) PushStruct_(Arena, sizeof(type)))
inline void * PushStruct_(memory_arena *Arena, size_t size) {

	Assert(Arena.Used + size <= Arena.size);
	void* Result = Arena->Base + Arena->Used;
	Arena->Used += size;
	return Result;
};

struct loaded_bitmap {
	int32 Width;
	int32 Height;
	uint32* Pixels;
};

struct entity {
	tile_map_position P; //or Position
	v2 dP; //Velocity of Player Position

	real32 Width;
	real32 Height;
};

struct game_state {

	memory_arena WorldArena;

	entity Player; // Multiple players? Monsters ?


	tile_map_position CameraP;

	world *World;

	loaded_bitmap BackDrop;
	loaded_bitmap HeroHead; //we need more images here, use the heromade assets?
};

struct game_memory {
	bool IsInitialized;
	//todo: get functions defined in main TestGame to here pointers
	uint64 PermanentStorageSize;
	void* PermanentStorage;

	debug_platform_read_entire_file *DebugReadEntireFile;
	debug_platform_free_file_memory *DebugFreeFileMemory;

};



#define GAME_UPDATE_AND_RENDER(name) void name(game_offscreen_buffer *BackBuffer,game_memory *GameMemory,game_input *GameInput)
typedef GAME_UPDATE_AND_RENDER(game_update_and_render);



#endif /* GAMEWORLD_H_ */
