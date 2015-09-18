/*
 * GameWorld_entity.h
 *
 *  Created on: Sep 4, 2015
 *      Author: jvanbro
 */

#ifndef GAMEWORLD_ENTITY_H_
#define GAMEWORLD_ENTITY_H_

#define InvalidP V3(100000.0f,100000.0f,100000.0f)

inline bool32 IsSet(sim_entity *Entity, uint32 EntityFlag) {
	return (Entity->Flags & EntityFlag);
}
;

inline void AddFlags(sim_entity * Entity, uint32 Flag) {
	Entity->Flags |= Flag;
}
;

inline void ClearFlags(sim_entity * Entity, sim_entity_flags Flag) {
	Entity->Flags &= ~Flag;
}
;

inline void MakeEntityNonSpatial(sim_entity *Entity) {
	Entity->P = InvalidP;
	AddFlags(Entity, EntityFlag_Nonspatial);
}

inline void MakeEntitySpatial(sim_entity *Entity, v3 P, v3 dP) {
	Entity->P = P;
	Entity->dP = dP;
	ClearFlags(Entity, EntityFlag_Nonspatial);

}

inline v3 GetEntityGroundPoint(sim_entity * Entity) {
	v3 Result = Entity->P; // P Is on the GROUND!!
	return Result;
}

inline real32 GetStairGround(sim_entity * Entity, v3 AtGroundPoint) {

	rectangle2 RegionRect = RectCenterDim(Entity->P.xy,Entity->WalkableDim);
	v2 Bary = Clamp01(GetBarycentric(RegionRect, AtGroundPoint.xy));

	// TODO(casey): Needs work :)
	real32 Result = Entity->P.z + Bary.y * Entity->WalkableHeight; //Lerp(RegionRect.Min.z, Bary.y, RegionRect.Max.z);

	return Result;
}

#endif /* GAMEWORLD_ENTITY_H_ */
