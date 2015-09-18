/*
 * GameWorld_sim_region.h
 *
 *  Created on: Sep 4, 2015
 *      Author: jvanbro
 */

#ifndef GAMEWORLD_SIM_REGION_H_
#define GAMEWORLD_SIM_REGION_H_

#include "GameWorld.h"


enum entity_type {
	EntityType_Null,
	EntityType_Space,
	EntityType_Player,
	EntityType_Wall,
	EntityType_Familiar,
	EntityType_Monster,
	EntityType_Sword,
	EntityType_Stairwell,

};

struct sim_entity;

struct entity_reference {
	sim_entity *Ptr;
	uint32 Index;
};



enum sim_entity_flags: uint32_t {

	EntityFlag_Collides = (1 << 0),
	EntityFlag_Moveable = (1 << 1),
	EntityFlag_Nonspatial = (1 << 2),
	EntityFlag_ZSupported = (1 << 3),
	EntityFlag_Traversable = (1 << 4),

	EntityFlag_Simming = (1 << 30),
};

struct sim_entity_collision_volume {
	v3 OffsetP;
	v3 Dim;
};

struct sim_entity_collision_volume_group {
	sim_entity_collision_volume TotalVolume; //V3?

	uint32 VolumeCount;
	sim_entity_collision_volume *Volumes;
};

struct sim_entity {

	uint32 StorageIndex;
	bool32 Updateable;

	entity_type Type;
	uint32 Flags;

	v3 P; //relative to the camera
	v3 dP; //Velocity of Player Position

//	uint32 ChunkZ;
	sim_entity_collision_volume_group *Collision;


	int32 dAbsTileZ; //This is for stairs or a z layer Index

	//Animation specifics
	uint32 FacingDirection;
	real32 tBob;

	//Health
	uint32 HitPointMax;
	uint32 HitPoints;

	entity_reference Sword;
	real32 DistanceLimit; //Sword or projectile distance max

	//only for stairs
	v2 WalkableDim; //Needs to be refactored to coll groups ?
	real32 WalkableHeight;

};



struct sim_entity_hash {
	sim_entity *Ptr;
	uint32 Index;
};

struct sim_region {

	world *World;
	world_position Origin;
	rectangle3 Bounds;
	rectangle3 UpdateableBounds;

	uint32 MaxEntityCount; //??
	uint32 EntityCount;
	sim_entity *Entities;

	sim_entity_hash Hash[4096];
};

#endif /* GAMEWORLD_SIM_REGION_H_ */
