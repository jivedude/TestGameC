/*
 * GameWorld_entity.h
 *
 *  Created on: Sep 4, 2015
 *      Author: jvanbro
 */

#ifndef GAMEWORLD_ENTITY_H_
#define GAMEWORLD_ENTITY_H_

#define InvalidP V3(100000.0f,100000.0f,100000.0f)


inline bool32 IsSet(sim_entity *Entity,uint32 EntityFlag) {
	return (Entity->Flags & EntityFlag);
};


inline void AddFlag(sim_entity * Entity, sim_entity_flags Flag) {
 Entity->Flags |= Flag;
};

inline void ClearFlag(sim_entity * Entity, sim_entity_flags Flag) {
 Entity->Flags &= ~Flag;
};


inline void MakeEntityNonSpatial(sim_entity *Entity) {
	Entity->P = InvalidP;
	AddFlag(Entity,EntityFlag_Nonspatial);
}

inline void MakeEntitySpatial(sim_entity *Entity, v3 P,v3 dP) {
	Entity->P = P;
	Entity->dP = dP;
	ClearFlag(Entity,EntityFlag_Nonspatial);

}

#endif /* GAMEWORLD_ENTITY_H_ */
