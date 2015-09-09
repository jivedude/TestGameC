/*
 * GameWorld.sim_region.cpp
 *
 *  Created on: Sep 4, 2015
 *      Author: jvanbro
 */

#include "GameWorld_sim_region.h"

internal sim_entity_hash *
GetHashFromStorageIndex(sim_region *SimRegion, uint32 Index) {

	sim_entity_hash *Result = 0;

	uint32 HashValue = Index;
	for (uint32 Offset = 0; Offset < ArrayCount(SimRegion->Hash); ++Offset) {
		uint32 HashMask = (ArrayCount(SimRegion->Hash) - 1);
		uint32 HashIndex = ((HashValue + Offset) & HashMask);
		sim_entity_hash *Entry = SimRegion->Hash + HashIndex;
		if ((Entry->Index == 0) || (Entry->Index == Index)) {
			Result = Entry;
			break;
		}
	}

	return Result;
}

inline v2 GetSimSpaceP(sim_region *SimRegion, low_entity *Stored) {

	//TODO: Should this invalid pos be a NaN or another signal value?
	v2 Result = InvalidP;
	if (!IsSet(&Stored->Sim, EntityFlag_Nonspatial)) {
		world_difference Diff = Subtract(SimRegion->World, &Stored->P, &SimRegion->Origin);
		Result = Diff.dXY;
	}

	return (Result);
}

inline sim_entity *
GetEntityByStorageIndex(sim_region *SimRegion, uint32 StorageIndex) {
	sim_entity_hash *Entry = GetHashFromStorageIndex(SimRegion, StorageIndex);
	return Entry->Ptr;
}

internal sim_entity* AddEntity(game_state *GameState, sim_region *SimRegion, uint32 StorageIndex, low_entity *Source,
		v2 *SimP);

inline void LoadEntityReference(game_state *GameState, sim_region *SimRegion, entity_reference *Ref) {
	if (Ref->Index) {
		sim_entity_hash *Entry = GetHashFromStorageIndex(SimRegion, Ref->Index); //What if this isnt mapped yet?
		if (Entry->Ptr == 0) {
			Entry->Index = Ref->Index;
			low_entity *LowEntity = GetLowEntity(GameState, Ref->Index);
			v2 SimP = GetSimSpaceP(SimRegion, LowEntity);
			Entry->Ptr = AddEntity(GameState, SimRegion, Ref->Index, LowEntity, &SimP);
		}
		Ref->Ptr = Entry->Ptr;
	}
}

inline void StoreEntityReference(entity_reference *Ref) {
	if (Ref->Ptr != 0) {
		Ref->Index = Ref->Ptr->StorageIndex;
	}
}

internal sim_entity* AddEntityRaw(game_state *GameState, sim_region *SimRegion, uint32 StorageIndex,
		low_entity *Source) {
	Assert(StorageIndex);
	sim_entity *Entity = 0;
	sim_entity_hash *Entry = GetHashFromStorageIndex(SimRegion, StorageIndex);
	if (Entry->Ptr == 0) {
		if (SimRegion->EntityCount < SimRegion->MaxEntityCount) //check for enough sapce?
				{
			Entity = SimRegion->Entities + SimRegion->EntityCount++;
			Entry->Index = StorageIndex;
			Entry->Ptr = Entity;

			if (Source) {
				// TODO(casey): This should really be a decompression step, not
				// a copy!
				*Entity = Source->Sim;
				LoadEntityReference(GameState, SimRegion, &Entity->Sword);

				Assert(!IsSet(&Source->Sim, EntityFlag_Simming));
				AddFlag(&Source->Sim, EntityFlag_Simming);
			}
			Entity->StorageIndex = StorageIndex;
			Entity->Updateable = false;
		} else {
			//Assert(1!=0);
		}
	}
	return Entity;
}

internal sim_entity*
AddEntity(game_state *GameState, sim_region *SimRegion, uint32 StorageIndex, low_entity *Source, v2 *SimP) {
	sim_entity *Dest = AddEntityRaw(GameState, SimRegion, StorageIndex, Source);
	if (Dest) {
		if (SimP) {
			Dest->P = *SimP;
			Dest->Updateable = IsInRectangle(SimRegion->UpdateableBounds, Dest->P);
		} else {
			Dest->P = GetSimSpaceP(SimRegion, Source);
		}
	}
	return Dest;

}

internal sim_region* BeginSim(memory_arena *SimArena, game_state *GameState, world *World, world_position Origin,
		rectangle2 Bounds) {

	sim_region *SimRegion = PushStruct(SimArena, sim_region);
	ZeroStruct(SimRegion->Hash);
	SimRegion->MaxEntityCount = 4096;
	SimRegion->EntityCount = 0;
	SimRegion->Entities = PushArray(SimArena, SimRegion->MaxEntityCount, sim_entity);

	real32 UpdateSafetyMargin = 1.0f;
	SimRegion->World = World;
	SimRegion->Origin = Origin;
	SimRegion->Bounds = AddRadiusToRectangle(Bounds, UpdateSafetyMargin, UpdateSafetyMargin);
	SimRegion->UpdateableBounds = Bounds;

	world_position MinChunkP = MapIntoChunkSpace(World, Origin, GetMinCorner(Bounds));
	world_position MaxChunkP = MapIntoChunkSpace(World, Origin, GetMaxCorner(Bounds));

	for (int32 ChunkY = MinChunkP.ChunkY; ChunkY <= MaxChunkP.ChunkY; ++ChunkY) {
		for (int32 ChunkX = MinChunkP.ChunkX; ChunkX <= MaxChunkP.ChunkX; ++ChunkX) {
			world_chunk* Chunk = GetWorldChunk(World, ChunkX, ChunkY, Origin.ChunkZ);
			if (Chunk) {
				for (world_entity_block *Block = &Chunk->FirstBlock; Block; Block = Block->Next) {
					for (uint32 EntityIndexIndex = 0; EntityIndexIndex < Block->EntityCount; ++EntityIndexIndex) {
						uint32 LowEntityIndex = Block->LowEntityIndex[EntityIndexIndex];
						low_entity *Low = GameState->LowEntities + LowEntityIndex;
						if (!IsSet(&Low->Sim, EntityFlag_Nonspatial)) {
							v2 SimSpaceP = GetSimSpaceP(SimRegion, Low);
							if (IsInRectangle(Bounds, SimSpaceP)) {

								AddEntity(GameState, SimRegion, LowEntityIndex, Low, &SimSpaceP);

							}
						}

					}
				}
			}
		}
	}
	return SimRegion;
}

internal void EndSim(sim_region *SimRegion, game_state *GameState) {
	sim_entity *Entity = SimRegion->Entities;
	for (uint32 EntityIndex = 0; EntityIndex < SimRegion->EntityCount; ++EntityIndex, Entity++) {
		//StoreEntity(Entity)

		low_entity * Stored = GameState->LowEntities + Entity->StorageIndex;

		Assert(IsSet(&Stored->Sim,EntityFlag_Simming));
		Stored->Sim = *Entity;
		Assert(!IsSet(&Stored->Sim,EntityFlag_Simming));

		StoreEntityReference(&Entity->Sword);

		world_position NewP =
				IsSet(Entity, EntityFlag_Nonspatial) ?
						NullPosition() : MapIntoChunkSpace(GameState->World, SimRegion->Origin, Entity->P);
		ChangeEntityLocation(&GameState->WorldArena, GameState->World, Entity->StorageIndex, Stored, NewP);

		if (Entity->StorageIndex == GameState->CameraFollowingEntityIndex) {

			world_position NewCameraP = GameState->CameraP;

			NewCameraP.ChunkZ = Stored->P.ChunkZ;

#if 0
			if (CameraFollowingEntity->P.X > (12.0f * World->TileSideInMeters)) {
				NewCameraP.AbsTileX += 23;
			}
			if (CameraFollowingEntity->P.X < (-12.0f * World->TileSideInMeters)) {
				NewCameraP.AbsTileX -= 23;
			}

			if (CameraFollowingEntity->P.Y > (7.0f * World->TileSideInMeters)) {
				NewCameraP.AbsTileY += 13;
			}
			if (CameraFollowingEntity->P.Y < (-7.0f * World->TileSideInMeters)) {
				NewCameraP.AbsTileY -= 13;
			}
#else
			NewCameraP = Stored->P; //smooth scrolling
#endif
			GameState->CameraP = NewCameraP;
			//	SimCameraRegion(GameState);
		}
	}
}

internal bool32 TestWall(real32 WallX, real32 RelX, real32 RelY, real32 PlayerDeltaX, real32 PlayerDeltaY, real32 *tMin,
		real32 MinY, real32 MaxY) {
	real32 tEpsilon = 0.0001f;
	if (PlayerDeltaX != 0.0f) {
		real32 tResult = (WallX - RelX) / PlayerDeltaX;
		real32 Y = RelY + tResult * PlayerDeltaY;
		if ((tResult > 0) && (*tMin > tResult)) {
			if ((Y >= MinY) && (Y <= MaxY)) {
				*tMin = Maximum(0.0f, tResult - tEpsilon);
				return true;
			}
		}
	}
	return false;
}


internal bool32
ShouldCollide(game_state *GameState, sim_entity *A, sim_entity *B)
{
    bool32 Result = false;

    if(A->StorageIndex > B->StorageIndex)
    {
        sim_entity *Temp = A;
        A = B;
        B = Temp;
    }

    if(!IsSet(A, EntityFlag_Nonspatial) &&
       !IsSet(B, EntityFlag_Nonspatial))
    {
        // TODO(casey): Property-based logic goes here
        Result = true;
    }

    // TODO(casey): BETTER HASH FUNCTION
    uint32 HashBucket = A->StorageIndex & (ArrayCount(GameState->CollisionRuleHash) - 1);
    for(pairwise_collision_rule *Rule = GameState->CollisionRuleHash[HashBucket];
        Rule;
        Rule = Rule->NextInHash)
    {
        if((Rule->StorageIndexA == A->StorageIndex) &&
           (Rule->StorageIndexB == B->StorageIndex))
        {
            Result = Rule->ShouldCollide;
            break;
        }
    }

    return(Result);
}

internal bool32
HandleCollision(sim_entity *A, sim_entity *B)
{
    bool32 StopsOnCollision = false;

    if(A->Type == EntityType_Sword)
    {
        StopsOnCollision = false;
    }
    else
    {
        StopsOnCollision = true;
    }

    if(A->Type > B->Type)
    {
        sim_entity *Temp = A;
        A = B;
        B = Temp;
    }

    if((A->Type == EntityType_Monster) &&
       (B->Type == EntityType_Sword))
    {
        if(A->HitPointMax > 0)
        {
            A->HitPoints -=50;
        }
    }

    // TODO(casey): Stairs
//            Entity->AbsTileZ += HitLow->dAbsTileZ;

    return(StopsOnCollision);
}


//velocity
internal void MoveEntity(game_state *GameState, sim_region *SimRegion, sim_entity *Entity, real32 dt, move_spec *MoveSpec, v2 ddP) {

	Assert(!IsSet(Entity,EntityFlag_Nonspatial));
	//world *World = SimRegion->World;

	if (MoveSpec->UnitMaxAccelVector) {
		real32 ddPLength = LengthSq(ddP);
		if (ddPLength > 1.0f) {
			ddP *= (1.0f / SquareRoot(ddPLength));
		}
	}

	ddP *= MoveSpec->Acceleration; // acceleration
	ddP += -MoveSpec->Drag * Entity->dP; //the resistance
//printf("ddP :%.02f:%.02f\n", ddP.X, ddP.Y);

	v2 OldPlayerP = Entity->P;
	v2 PlayerDelta = (0.5f * ddP * Square(dt) + Entity->dP * dt);
	Entity->dP = ddP * dt + Entity->dP;
//v2 NewPlayerP = OldPlayerP + PlayerDelta;
//printf("Player Vel : %.02f - .%02f\n", Entity->dP.X, Entity->dP.Y);
//printf("Player Pos : %.02f - .%02f\n" ,Entity->P.X,Entity->P.Y );

	real32 ddZ = -9.8f;
	Entity->Z = 0.5f * ddZ * Square(dt) + Entity->dZ * dt + Entity->Z;
	Entity->dZ = ddZ * dt + Entity->dZ;
	if (Entity->Z < 0) {
		Entity->Z = 0;
	}

	real32 DistanceRemaining = Entity->DistanceLimit;
	if (DistanceRemaining == 0.0f) {
		DistanceRemaining = 10000.0f;
	}

	for (uint32 Iterations = 0; Iterations < 4; Iterations++) {
		real32 tMin = 1.0f;
		real32 PlayerDeltaLength = Length(PlayerDelta);
		//todo: do we need an epsilon? like 0.00001f ?
		if (PlayerDeltaLength > 0.0f) {
			if (PlayerDeltaLength > DistanceRemaining) {
				tMin = DistanceRemaining / PlayerDeltaLength;
			}

			v2 WallNormal = { };
			sim_entity *Hit = 0;

			v2 DesiredPosition = Entity->P + PlayerDelta;

			if (!IsSet(Entity, EntityFlag_Nonspatial)) {
				for (uint32 TestEntityIndex = 0; TestEntityIndex < SimRegion->EntityCount; ++TestEntityIndex) {

					sim_entity *TestEntity = SimRegion->Entities + TestEntityIndex;
					if (ShouldCollide(GameState, Entity, TestEntity)) {
						//if (TestEntity != Entity) {
						///if (IsSet(TestEntity, EntityFlag_Collides) && !IsSet(TestEntity, EntityFlag_Nonspatial)) {

						real32 DiameterW = TestEntity->Width + Entity->Width;
						real32 DiameterH = TestEntity->Height + Entity->Height;

						v2 MinCorner = -0.5f * V2(DiameterW, DiameterH);
						v2 MaxCorner = 0.5f * V2(DiameterW, DiameterH);

						v2 Rel = Entity->P - TestEntity->P;

						//Note: Test all four wall and take the minimum t

						if (TestWall(MinCorner.X, Rel.X, Rel.Y, PlayerDelta.X, PlayerDelta.Y, &tMin, MinCorner.Y,
								MaxCorner.Y)) { //Test against LeftWall
							WallNormal = v2 { -1.0f, 0.0f };
							Hit = TestEntity;
						}

						if (TestWall(MaxCorner.X, Rel.X, Rel.Y, PlayerDelta.X, PlayerDelta.Y, &tMin, MinCorner.Y,
								MaxCorner.Y)) { //Test against RightWall
							WallNormal = v2 { 1.0f, 0.0f };
							Hit = TestEntity;
						}
						if (TestWall(MinCorner.Y, Rel.Y, Rel.X, PlayerDelta.Y, PlayerDelta.X, &tMin, MinCorner.X,
								MaxCorner.X)) { //Test against TopWall
							WallNormal = v2 { 0.0f, -1.0f };
							Hit = TestEntity;
						}
						if (TestWall(MaxCorner.Y, Rel.Y, Rel.X, PlayerDelta.Y, PlayerDelta.X, &tMin, MinCorner.X,
								MaxCorner.X)) { //Test against BottomWall
							WallNormal = v2 { 0.0f, 1.0f };
							Hit = TestEntity;
						}
						//}
					}
				}
			}

			Entity->P += tMin * PlayerDelta;
			DistanceRemaining -= tMin * PlayerDeltaLength;
			if (Hit) {

				bool32 StopsOnCollision = HandleCollision(Entity, Hit); //Callbacks ?
				// Do things like Z-Order etc...
				PlayerDelta = DesiredPosition - Entity->P;
				if (StopsOnCollision) {
					Entity->dP = Entity->dP - 1 * Inner(Entity->dP, WallNormal) * WallNormal;
					PlayerDelta = PlayerDelta - 1 * Inner(PlayerDelta, WallNormal) * WallNormal;
				}else
                {
                    AddCollisionRule(GameState, Entity->StorageIndex, Hit->StorageIndex, false);
                }

				//ChunkZ repositioning
				//TODO stairs
				//Entity->AbsTileZ += HitLow->Sim.dAbsTileZ;
			} else {
				break;
			}
		} else {
			break;
		}
	}
	if (Entity->DistanceLimit != 0.0f) {
		Entity->DistanceLimit = DistanceRemaining;
	}

}

