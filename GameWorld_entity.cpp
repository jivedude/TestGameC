/*
 * GameWorld_entity.cpp
 *
 *  Created on: Sep 4, 2015
 *      Author: jvanbro
 */

#include "GameWorld.h"



inline move_spec DefaultMoveSpec() {
	move_spec MoveSpec;
	MoveSpec.UnitMaxAccelVector = false;
	MoveSpec.Acceleration = 0.0f;
	MoveSpec.Drag = 0.0f;
	return MoveSpec;
}

inline void UpdateFamiliar(sim_region *SimRegion, sim_entity *Entity, real32 dt) {
	//We have the player, player is always an high

}

inline void UpdateMonster(sim_region *SimRegion, sim_entity *Entity, real32 dt) {

}

inline void UpdateSword(sim_region *SimRegion, sim_entity *Entity, real32 dt) {
	//if (!IsSet(Entity,EntityFlag_Nonspatial)) {

	//}
}



