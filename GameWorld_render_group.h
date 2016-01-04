/*
 * GameWorld_render_group.h
 *
 *  Created on: Sep 16, 2015
 *      Author: jvanbro
 */

#ifndef GAMEWORLD_RENDER_GROUP_H_
#define GAMEWORLD_RENDER_GROUP_H_

#include "GameWorld.h"

/*
 * NOTE:
 *
 * 1/ Everywhere outside the renderer, Y always goes up!
 *
 * 2/ All bitmaps, including the render target are assumed to bottom-up
 *    - first row point points to the botton-most row on screen
 *
 * 3/ Unless otherwise specified, all inputs to the renderer are in world coordinate ("meters"), NOT pixels
 *
 * 4/ Z is a special coordinate because its broken up into discrete slices
 *     and the rendereractually understands these slices.
 */

struct loaded_bitmap {
	v2 AlignPercentage;
	real32 WidthHeightRatio;
	real32 NativeHeight;

	int32 Width;
	int32 Height;
	int32 Pitch;
	void *Memory;
};

struct environment_map {
	// NOTE LOD[0] is 2^WidthPow2 x 2^HeightPow2
	//uint32 WidthPow2;
	//uint32 HeightPow2;
	loaded_bitmap LOD[4];
	real32 Pz;
};

struct render_basis {
	v3 P;
};

enum render_group_entry_type {
	RenderGroupEntryType_render_entry_clear,
	RenderGroupEntryType_render_entry_bitmap,
	RenderGroupEntryType_render_entry_rectangle,
	RenderGroupEntryType_render_entry_coordinate_system,
};
struct render_group_entry_header {
	render_group_entry_type Type;
};

struct render_entry_clear {
	v4 Color;
	//real32 R, G, B, A;
};

struct render_entry_coordinate_system {

	v2 Origin;
	v2 XAxis;
	v2 YAxis;
	v4 Color;
	loaded_bitmap* Texture;
	loaded_bitmap* NormalMap;

	environment_map *Top;
	environment_map *Middle;
	environment_map *Bottom;

};

struct render_entry_base {
	render_basis *Basis;
	v3 Offset;
};

struct render_entry_bitmap {

	render_entry_base EntityBasis;
	loaded_bitmap *Bitmap;
	v2 Size;
	v4 Color;

};

struct render_entry_rectangle {

	render_entry_base EntityBasis;
	v2 Dim;
	v4 Color;

	bool32 Filled;

};

struct render_group_camera {
	real32 FocalLength;
	real32 DistanceAboveGround;
};

struct render_group {
	render_basis *DefaultBasis;

	uint32 MaxPushBufferSize;
	uint32 PushBufferSize;
	uint8 *PushBufferBase;

	real32 GlobalAlpha;

	//camera options
	render_group_camera GameCamera;
	render_group_camera RenderCamera;

	real32 MetersToPixels; // Meters on the monitor you are viewing
	v2 MonitorHalfDimInMeters;

};

//function api
/*
internal void DrawRectangle(loaded_bitmap *Buffer, v2 RealMin, v2 RealMax, v4 Color, bool32 Filled = true);

inline render_group* AllocateRenderGroup(memory_arena* Arena, uint32 MaxPushBufferSize, real32 MetersToPixels);

inline void RenderGroupToOutput(render_group *RenderGroup, loaded_bitmap *OutputTarget);

inline void PushPiece(render_group *Group, loaded_bitmap *Bitmap, v2 Offset, real32 OffsetZ, v2 Align, v4 Color,
		real32 EntityZC);

inline void PushBitmap(render_group *Group, loaded_bitmap *Bitmap, v2 Offset, real32 OffsetZ, v2 Align, real32 Alpha =
		1.0f, real32 EntityZC = 1.0f);
inline void PushRect(render_group *Group, v2 Offset, real32 OffsetZ, v2 Dim, v4 Color, bool32 Filled = true,
		real32 EntityZC = 1.0f);

inline void Clear(render_group *Group, v4 Color);
*/

#endif /* GAMEWORLD_RENDER_GROUP_H_ */
