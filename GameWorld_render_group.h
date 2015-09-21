/*
 * GameWorld_render_group.h
 *
 *  Created on: Sep 16, 2015
 *      Author: jvanbro
 */

#ifndef GAMEWORLD_RENDER_GROUP_H_
#define GAMEWORLD_RENDER_GROUP_H_

#include "GameWorld.h"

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
	render_group_entry_header Header;
	v4 Color;
	//real32 R, G, B, A;
};

struct render_entry_coordinate_system {
	render_group_entry_header Header;
	v2 Origin;
	v2 XAxis;
	v2 YAxis;
	v4 Color;
	loaded_bitmap* Texture;
};

struct render_entry_base {
	render_basis *Basis;
	v2 Offset;

	real32 OffsetZ;
	real32 EntityZC;
};

struct render_entry_bitmap {
	render_group_entry_header Header;
	render_entry_base EntityBasis;
	loaded_bitmap *Bitmap;
	real32 A;

};

struct render_entry_rectangle {
	render_group_entry_header Header;
	render_entry_base EntityBasis;
	v2 Dim;
	real32 R;
	real32 G;
	real32 B;
	real32 A;

	bool32 Filled;

};

struct render_group {
	render_basis *DefaultBasis;
	real32 MetersToPixels;

	uint32 MaxPushBufferSize;
	uint32 PushBufferSize;
	uint8 *PushBufferBase;

};



#endif /* GAMEWORLD_RENDER_GROUP_H_ */
