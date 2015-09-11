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

inline v3 GetSimSpaceP(sim_region *SimRegion, low_entity *Stored) {

	//TODO: Should this invalid pos be a NaN or another signal value?
	v3 Result = InvalidP;
	if (!IsSet(&Stored->Sim, EntityFlag_Nonspatial)) {
		Result = Subtract(SimRegion->World, &Stored->P, &SimRegion->Origin);
	}

	return (Result);
}

inline sim_entity *
GetEntityByStorageIndex(sim_region *SimRegion, uint32 StorageIndex) {
	sim_entity_hash *Entry = GetHashFromStorageIndex(SimRegion, StorageIndex);
	return Entry->Ptr;
}

internal sim_entity* AddEntity(game_state *GameState, sim_region *SimRegion, uint32 StorageIndex, low_entity *Source,
		v3 *SimP);

inline void LoadEntityReference(game_state *GameState, sim_region *SimRegion, entity_reference *Ref) {
	if (Ref->Index) {
		sim_entity_hash *Entry = GetHashFromStorageIndex(SimRegion, Ref->Index); //What if this isnt mapped yet?
		if (Entry->Ptr == 0) {
			Entry->Index = Ref->Index;
			low_entity *LowEntity = GetLowEntity(GameState, Ref->Index);
			v3 SimP = GetSimSpaceP(SimRegion, LowEntity);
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
				AddFlags(&Source->Sim, EntityFlag_Simming);
			}
			Entity->StorageIndex = StorageIndex;
			Entity->Updateable = false;
		} else {
			//Assert(1!=0);
		}
	}
	return Entity;
}

internal bool32 EntityOverlapsRectangle(v3 P, v3 Dim, rectangle3 Rect) {
	rectangle3 Minkowski = AddRadiusToRectangle(Rect, Dim);
	bool32 Result = IsInRectangle(Minkowski, P);
	return Result;
}

internal sim_entity*
AddEntity(game_state *GameState, sim_region *SimRegion, uint32 StorageIndex, low_entity *Source, v3 *SimP) {
	sim_entity *Dest = AddEntityRaw(GameState, SimRegion, StorageIndex, Source);
	if (Dest) {
		if (SimP) {
			Dest->P = *SimP;
			Dest->Updateable = EntityOverlapsRectangle(Dest->P, Dest->Dim, SimRegion->UpdateableBounds);
		} else {
			Dest->P = GetSimSpaceP(SimRegion, Source);
		}
	}
	return Dest;

}

internal sim_region* BeginSim(memory_arena *SimArena, game_state *GameState, world *World, world_position Origin,
		rectangle3 Bounds, real32 dt) {

	sim_region *SimRegion = PushStruct(SimArena, sim_region);
	ZeroStruct(SimRegion->Hash);
	SimRegion->MaxEntityCount = 4096;
	SimRegion->EntityCount = 0;
	SimRegion->Entities = PushArray(SimArena, SimRegion->MaxEntityCount, sim_entity);

	real32 MaxEntityRadius = 5.0f;
	real32 MaxEntityVelocity = 10.0f;
	real32 UpdateSafetyMargin = MaxEntityRadius + (dt * MaxEntityVelocity);
	real32 UpdateSafetyMarginZ = 1.0f;
	SimRegion->World = World;
	SimRegion->Origin = Origin;
	SimRegion->UpdateableBounds = AddRadiusToRectangle(Bounds, V3(MaxEntityRadius, MaxEntityRadius, MaxEntityRadius));
	SimRegion->Bounds = AddRadiusToRectangle(SimRegion->UpdateableBounds,
			V3(UpdateSafetyMargin, UpdateSafetyMargin, UpdateSafetyMarginZ));

	world_position MinChunkP = MapIntoChunkSpace(World, Origin, GetMinCorner(SimRegion->Bounds));
	world_position MaxChunkP = MapIntoChunkSpace(World, Origin, GetMaxCorner(SimRegion->Bounds));

	for (int32 ChunkZ = MinChunkP.ChunkZ; ChunkZ <= MaxChunkP.ChunkZ; ++ChunkZ) {
		for (int32 ChunkY = MinChunkP.ChunkY; ChunkY <= MaxChunkP.ChunkY; ++ChunkY) {
			for (int32 ChunkX = MinChunkP.ChunkX; ChunkX <= MaxChunkP.ChunkX; ++ChunkX) {
				world_chunk* Chunk = GetWorldChunk(World, ChunkX, ChunkY, ChunkZ);
				if (Chunk) {
					for (world_entity_block *Block = &Chunk->FirstBlock; Block; Block = Block->Next) {
						for (uint32 EntityIndexIndex = 0; EntityIndexIndex < Block->EntityCount; ++EntityIndexIndex) {
							uint32 LowEntityIndex = Block->LowEntityIndex[EntityIndexIndex];
							low_entity *Low = GameState->LowEntities + LowEntityIndex;
							if (!IsSet(&Low->Sim, EntityFlag_Nonspatial)) {
								v3 SimSpaceP = GetSimSpaceP(SimRegion, Low);
								if (EntityOverlapsRectangle(SimSpaceP, Low->Sim.Dim, Bounds)) {

									AddEntity(GameState, SimRegion, LowEntityIndex, Low, &SimSpaceP);

								}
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
			real32 CamZOffset = NewCameraP.Offset_.Z;
			NewCameraP = Stored->P; //smooth scrolling
			NewCameraP.Offset_.Z = CamZOffset;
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

internal bool32 CanOverlap(game_state *GameState, sim_entity *Mover, sim_entity *Region) {
	bool32 Result = false;
	if (Mover != Region) {
		if (Region->Type == EntityType_Stairwell) {
			Result = true;
		}
	}
	return Result;
}

internal void HandleOverlap(game_state *GameState, sim_entity *Mover, sim_entity * Region, real32 dt, real32 *Ground) {
	if (Region->Type == EntityType_Stairwell) {
		rectangle3 RegionRect = RectCenterDim(Region->P, Region->Dim);
		v3 Bary = GetBarycentric(RegionRect, Mover->P);
		Bary = Clamp01(Bary);
		*Ground = Lerp(RegionRect.Min.Z, Bary.Y, RegionRect.Max.Z);
	}
}

internal bool32
SpeculativeCollide(sim_entity *Mover, sim_entity *Region)
{
    bool32 Result = true;

    if(Region->Type == EntityType_Stairwell)
    {
        rectangle3 RegionRect = RectCenterDim(Region->P, Region->Dim);
        v3 Bary = Clamp01(GetBarycentric(RegionRect, Mover->P));

        // TODO(casey): Needs work :)
        real32 Ground = Lerp(RegionRect.Min.Z, Bary.Y, RegionRect.Max.Z);
        real32 StepHeight = 0.1f;
        Result = ((AbsoluteValue(Mover->P.Z - Ground) > StepHeight) ||
                  ((Bary.Y > 0.1f) && (Bary.Y < 0.9f)));
    }

    return(Result);
}

internal bool32 CanCollide(game_state *GameState, sim_entity *A, sim_entity *B) {
	bool32 Result = false;
	if (A != B) {
		if (A->StorageIndex > B->StorageIndex) {
			sim_entity *Temp = A;
			A = B;
			B = Temp;
		}

		if (!IsSet(A, EntityFlag_Nonspatial) && !IsSet(B, EntityFlag_Nonspatial)) {
			// TODO(casey): Property-based logic goes here
			Result = true;
		}

		/*if ((A->Type == EntityType_Stairwell) || (B->Type == EntityType_Stairwell)) {
			Result = false;
		}*/

		// TODO(casey): BETTER HASH FUNCTION
		uint32 HashBucket = A->StorageIndex & (ArrayCount(GameState->CollisionRuleHash) - 1);
		for (pairwise_collision_rule *Rule = GameState->CollisionRuleHash[HashBucket]; Rule; Rule = Rule->NextInHash) {
			if ((Rule->StorageIndexA == A->StorageIndex) && (Rule->StorageIndexB == B->StorageIndex)) {
				Result = Rule->CanCollide;
				break;
			}
		}
	}

	return (Result);
}

internal bool32 HandleCollision(game_state *GameState, sim_entity *A, sim_entity *B) {
	bool32 StopsOnCollision = false;

	if (A->Type == EntityType_Sword) {
		AddCollisionRule(GameState, A->StorageIndex, B->StorageIndex, false);
		StopsOnCollision = false;
	} else {
		StopsOnCollision = true;
	}

	if (A->Type > B->Type) {
		sim_entity *Temp = A;
		A = B;
		B = Temp;
	}

	if ((A->Type == EntityType_Monster) && (B->Type == EntityType_Sword)) {
		if (A->HitPointMax > 0) {
			A->HitPoints -= 50;
		}
	}

	// TODO(casey): Stairs
//            Entity->AbsTileZ += HitLow->dAbsTileZ;

	return (StopsOnCollision);
}

//velocity
internal void MoveEntity(game_state *GameState, sim_region *SimRegion, sim_entity *Entity, real32 dt,
		move_spec *MoveSpec, v3 ddP) {

	Assert(!IsSet(Entity,EntityFlag_Nonspatial));

	world *World = SimRegion->World;

	if (Entity->Type == EntityType_Player) {
		int BreakHere = 1;
	}

	if (MoveSpec->UnitMaxAccelVector) {
		real32 ddPLength = LengthSq(ddP);
		if (ddPLength > 1.0f) {
			ddP *= (1.0f / SquareRoot(ddPLength));
		}
	}

	ddP *= MoveSpec->Acceleration; // acceleration
	ddP.XY += -MoveSpec->Drag * Entity->dP.XY; //the resistance
	if (!IsSet(Entity,EntityFlag_ZSupported)) {
		ddP += V3(0, 0, -9.8f); //Gravity
	}
//printf("ddP :%.02f:%.02f\n", ddP.X, ddP.Y);

	v3 OldPlayerP = Entity->P;
	v3 PlayerDelta = (0.5f * ddP * Square(dt) + Entity->dP * dt);
	Entity->dP = ddP * dt + Entity->dP;
//v2 NewPlayerP = OldPlayerP + PlayerDelta;
//printf("Player Vel : %.02f - .%02f\n", Entity->dP.X, Entity->dP.Y);
//printf("Player Pos : %.02f - .%02f\n" ,Entity->P.X,Entity->P.Y );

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

			v3 WallNormal = { };
			sim_entity *Hit = 0;

			v3 DesiredPosition = Entity->P + PlayerDelta;

			if (!IsSet(Entity, EntityFlag_Nonspatial)) {
				for (uint32 TestEntityIndex = 0; TestEntityIndex < SimRegion->EntityCount; ++TestEntityIndex) {

					sim_entity *TestEntity = SimRegion->Entities + TestEntityIndex;
					if (TestEntity->Type ==EntityType_Stairwell) {
						int breakTwo=1;
					}
					if (CanCollide(GameState, Entity, TestEntity)) {

						// TODO entituies have height?
						v3 MinkowskiDiameter = { TestEntity->Dim.X + Entity->Dim.X, TestEntity->Dim.Y + Entity->Dim.Y,
								TestEntity->Dim.Z + Entity->Dim.Z };

						v3 MinCorner = -0.5f * MinkowskiDiameter;
						v3 MaxCorner = 0.5f * MinkowskiDiameter;

						v3 Rel = Entity->P - TestEntity->P;

						//Note: Test all four wall and take the minimum t
						real32 tMinTest = tMin;
						v3 TestWallNormal = {};

						bool32 HitThis = false;
						if (TestWall(MinCorner.X, Rel.X, Rel.Y, PlayerDelta.X, PlayerDelta.Y, &tMinTest, MinCorner.Y,
								MaxCorner.Y)) { //Test against LeftWall
							TestWallNormal = V3(-1.0f, 0.0f, 0.0f);
							HitThis = true;
						}

						if (TestWall(MaxCorner.X, Rel.X, Rel.Y, PlayerDelta.X, PlayerDelta.Y, &tMinTest, MinCorner.Y,
								MaxCorner.Y)) { //Test against RightWall
							TestWallNormal = V3(1.0f, 0.0f, 0.0f);
							HitThis = true;
						}
						if (TestWall(MinCorner.Y, Rel.Y, Rel.X, PlayerDelta.Y, PlayerDelta.X, &tMinTest, MinCorner.X,
								MaxCorner.X)) { //Test against TopWall
							TestWallNormal = V3(0.0f, -1.0f, 0.0f);
							HitThis = true;
						}
						if (TestWall(MaxCorner.Y, Rel.Y, Rel.X, PlayerDelta.Y, PlayerDelta.X, &tMinTest, MinCorner.X,
								MaxCorner.X)) { //Test against BottomWall
							TestWallNormal = V3(0.0f, 1.0f, 0.0f);
							HitThis = true;
						}

						if(HitThis)
						{
							v3 TestP = Entity->P + tMinTest*PlayerDelta;
							if(SpeculativeCollide(Entity, TestEntity))
							{
								tMin = tMinTest;
								WallNormal = TestWallNormal;
								Hit = TestEntity;
							}
						}

					}
				}
			}

			Entity->P += tMin * PlayerDelta;
			DistanceRemaining -= tMin * PlayerDeltaLength;
			if (Hit) {

				// Do things like Z-Order etc...
				PlayerDelta = DesiredPosition - Entity->P;

				bool32 StopsOnCollision = HandleCollision(GameState, Entity, Hit); //Callbacks ?
				if (StopsOnCollision) {
					Entity->dP = Entity->dP - 1 * Inner(Entity->dP, WallNormal) * WallNormal;
					PlayerDelta = PlayerDelta - 1 * Inner(PlayerDelta, WallNormal) * WallNormal;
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

	real32 Ground = 0.0f;
	{
		// Handle overlapping events
		rectangle3 EntityRect = RectCenterDim(Entity->P, Entity->Dim);
		sim_entity *TestEntity = SimRegion->Entities;
		for (uint32 TestEntityIndex = 0; TestEntityIndex < SimRegion->EntityCount; ++TestEntityIndex, TestEntity++) {
			if (CanOverlap(GameState, Entity, TestEntity)) {
				rectangle3 TestRect = RectCenterDim(TestEntity->P, TestEntity->Dim);
				if (RectanglesIntersect(EntityRect, TestRect)) {
					//PRocess overlap rules (Enter/Exit? )
					HandleOverlap(GameState, Entity, TestEntity, dt, &Ground);

				}
			}
		}
	}

	if ((Entity->P.Z <= Ground) ||
			(IsSet(Entity,EntityFlag_ZSupported) &&
			(Entity->dP.Z == 0.0f))) {
		Entity->P.Z = Ground;
		Entity->dP.Z = 0;
		AddFlags(Entity,EntityFlag_ZSupported);
	} else {
		ClearFlags(Entity,EntityFlag_ZSupported);
	}

	if (Entity->DistanceLimit != 0.0f) {
		Entity->DistanceLimit = DistanceRemaining;
	}

	if ((Entity->dP.X == 0.0f) && (Entity->dP.Y == 0.0f)) {
		// NOTE(casey): Leave FacingDirection whatever it was
	} else if (AbsoluteValue(Entity->dP.X) > AbsoluteValue(Entity->dP.Y)) {
		if (Entity->dP.X > 0) {
			Entity->FacingDirection = 0;
		} else {
			Entity->FacingDirection = 2;
		}
	} else {
		if (Entity->dP.Y > 0) {
			Entity->FacingDirection = 1;
		} else {
			Entity->FacingDirection = 3;
		}
	}
}

