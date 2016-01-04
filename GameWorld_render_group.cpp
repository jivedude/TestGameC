/*
 * GameWorld_render_group.cpp
 *
 *  Created on: Sep 16, 2015
 *      Author: jvanbro
 */

//#include "GameWorld_render_group.h"
inline v4 Create4x8(uint32 Value) {
	v4 Result = { (real32) ((Value >> 16) & 0xFF), (real32) ((Value >> 8) & 0xFF), (real32) ((Value >> 0) & 0xFF),
			(real32) ((Value >> 24) & 0xFF) };
	return Result;
}

inline v4 SRGB255ToLinear1(v4 C) {
	v4 Result;

	real32 Inv255 = 1.0f / 255.0f;

	//TODO do we want gamma correction?
	/*Result.r = Square(Inv255 * C.r);
	 Result.g = Square(Inv255 * C.g);
	 Result.b = Square(Inv255 * C.b);
	 Result.a = Inv255 * C.a;*/

	Result.r = Inv255 * C.r;
	Result.g = Inv255 * C.g;
	Result.b = Inv255 * C.b;
	Result.a = Inv255 * C.a;
	return (Result);
}
struct bilinear_sample {
	uint32 A;
	uint32 B;
	uint32 C;
	uint32 D;
};

inline bilinear_sample BilinearSample(loaded_bitmap* Texture, int32 x, int32 y) {

	bilinear_sample Result;
	uint8* TexelPtr = (uint8*) Texture->Memory + (y * Texture->Pitch) + x * sizeof(uint32);
	Result.A = *(uint32*) (TexelPtr);
	Result.B = *(uint32*) (TexelPtr + sizeof(uint32));
	Result.C = *(uint32*) (TexelPtr + Texture->Pitch);
	Result.D = *(uint32*) (TexelPtr + Texture->Pitch + sizeof(uint32));
	return Result;
}

inline v4 BilinearBlend(bilinear_sample TexelSample, real32 fX, real32 fY) {
	v4 TexelA = Create4x8(TexelSample.A);
	v4 TexelB = Create4x8(TexelSample.B);
	v4 TexelC = Create4x8(TexelSample.C);
	v4 TexelD = Create4x8(TexelSample.D);

	TexelA = SRGB255ToLinear1(TexelA);
	TexelB = SRGB255ToLinear1(TexelB);
	TexelC = SRGB255ToLinear1(TexelC);
	TexelD = SRGB255ToLinear1(TexelD);

	v4 Texel = Lerp(Lerp(TexelA, fX, TexelB), fY, Lerp(TexelC, fX, TexelD));
	return Texel;

}

inline v4 UnscaleAndBiasNormal(v4 Normal) {
	v4 Result;

	real32 Inv255 = 1.0f / 255.0f;
	Result.x = -1.0f + 2.0f * (Inv255 * Normal.x);
	Result.y = -1.0f + 2.0f * (Inv255 * Normal.y);
	Result.z = -1.0f + 2.0f * (Inv255 * Normal.z);

	Result.w = Inv255 * Normal.w;
	return Result;
}

inline v4 Linear1ToSRGB255(v4 C) {
	v4 Result;

	real32 One255 = 255.0f;

	/*Result.r = One255 * SquareRoot(C.r);
	 Result.g = One255 * SquareRoot(C.g);
	 Result.b = One255 * SquareRoot(C.b);*/
	Result.r = One255 * (C.r);
	Result.g = One255 * (C.g);
	Result.b = One255 * (C.b);
	Result.a = 255.0f * C.a;

	return (Result);
}

internal render_group *
AllocateRenderGroup(memory_arena *Arena, uint32 MaxPushBufferSize,uint32 ResolutionPixelsX, uint32 ResolutionPixelsY) {
	render_group *Result = PushStruct(Arena, render_group);
	Result->PushBufferBase = (uint8 *) PushSize(Arena, MaxPushBufferSize);

	Result->DefaultBasis = PushStruct(Arena, render_basis);
	Result->DefaultBasis->P = V3(0, 0, 0);

	Result->MaxPushBufferSize = MaxPushBufferSize;
	Result->PushBufferSize = 0;
	Result->GlobalAlpha = 1.0f;

	Result->GameCamera.FocalLength = 0.4f;
	Result->GameCamera.DistanceAboveGround = 5.0f;
	Result->RenderCamera = Result->GameCamera;
	Result->RenderCamera.DistanceAboveGround = 10.0f;

	Result->MetersToPixels = (real32) ResolutionPixelsX*0.6f; //How big is the monitor. This is a first in gaming history, you have to specify how big a monitor is on which you are playing.
	real32 PixelsToMeters = 1.0f / Result->MetersToPixels;
	Result->MonitorHalfDimInMeters =  { 0.5f *ResolutionPixelsX * PixelsToMeters,0.5f * ResolutionPixelsY * PixelsToMeters};
	return (Result);
}

#define PushRenderElement(Group, type) (type *) PushRenderElement_(Group,sizeof(type), RenderGroupEntryType_##type)

inline void* PushRenderElement_(render_group *Group, uint32 Size, render_group_entry_type Type) {
	void* Result = 0;

	Size += sizeof(render_group_entry_header);
	if ((Group->PushBufferSize + Size) < Group->MaxPushBufferSize) {
		render_group_entry_header *Header =
				(render_group_entry_header *) (Group->PushBufferBase + Group->PushBufferSize);
		Group->PushBufferSize += Size;
		Header->Type = Type;
		Result = Header + 1;

	} else {
		InvalidCodePath; //not enough mem
	}
	return Result;

}

inline void PushBitmap(render_group *Group, loaded_bitmap *Bitmap, v3 Offset, real32 Height, v4 Color = V4(1, 1, 1, 1)) {

	//PushPiece(Group, Bitmap, Offset, OffsetZ, Align, V4(1.0f, 1.0f, 1.0f, Alpha), EntityZC);

	render_entry_bitmap *Piece = (render_entry_bitmap *) PushRenderElement(Group, render_entry_bitmap);
	if (Piece) {

		Piece->EntityBasis.Basis = Group->DefaultBasis;
		Piece->Bitmap = Bitmap;
		v2 Size = V2(Height*Bitmap->WidthHeightRatio, Height);
		Piece->Size = Size;
		Piece->Color = Group->GlobalAlpha * Color;
		v2 Align = Hadamard(Bitmap->AlignPercentage , Size);
		Piece->EntityBasis.Offset = Offset - V3(Align, 0);

	}
}

inline void PushRect(render_group *Group, v3 Offset, v2 Dim, v4 Color, bool32 Filled = true) {

	render_entry_rectangle *Piece = (render_entry_rectangle *) PushRenderElement(Group, render_entry_rectangle);

	Piece->EntityBasis.Basis = Group->DefaultBasis;
	Piece->EntityBasis.Offset = Offset - V3(0.5f * Dim, 0); //+ V2(-HalfDim.x, HalfDim.y);

	Piece->Color = Color;
	Piece->Filled = Filled;
	Piece->Dim = Dim;
}

inline void Clear(render_group *Group, v4 Color) {
	render_entry_clear *Entry = (render_entry_clear *) PushRenderElement(Group, render_entry_clear);
	Entry->Color = Color;
}

inline render_entry_coordinate_system* PushCoords(render_group *Group, v2 Origin, v2 XAxis, v2 YAxis, v4 Color,
		loaded_bitmap *Texture, loaded_bitmap *NormalMap, environment_map *Top, environment_map *Middle,
		environment_map *Bottom) {
	render_entry_coordinate_system *Entry = (render_entry_coordinate_system *) PushRenderElement(
			Group, render_entry_coordinate_system);
	if (Entry) {
		Entry->Origin = Origin;
		Entry->XAxis = XAxis;
		Entry->YAxis = YAxis;
		Entry->Color = Color;
		Entry->Texture = Texture;
		Entry->NormalMap = NormalMap;
		Entry->Top = Top;
		Entry->Middle = Middle;
		Entry->Bottom = Bottom;
	}
	return Entry;
}

internal void DrawRectangle(loaded_bitmap *Buffer, v2 RealMin, v2 RealMax, v4 Color, bool32 Filled = true) {

	real32 R = Color.r;
	real32 G = Color.g;
	real32 B = Color.b;
	real32 A = Color.a;

	int32 MinX = RoundReal32ToInt32(RealMin.x);
	int32 MinY = RoundReal32ToInt32(RealMin.y);
	int32 MaxX = RoundReal32ToInt32(RealMax.x);
	int32 MaxY = RoundReal32ToInt32(RealMax.y);

	if (MinX < 0)
		MinX = 0;
	if (MinY < 0)
		MinY = 0;
	if (MaxX > (int32) Buffer->Width)
		MaxX = Buffer->Width;
	if (MaxY > (int32) Buffer->Height)
		MaxY = Buffer->Height;

	uint32 PixelColor = (RoundReal32ToInt32(A * 255.0f) << 24) | (RoundReal32ToInt32(R * 255.0f) << 16)
			| (RoundReal32ToInt32(G * 255.0f) << 8) | (RoundReal32ToInt32(B * 255.0f) << 0);
//	uint32 ColorBlue = 0xFF0000FF;
	uint8 *Row = ((uint8*) Buffer->Memory + MinY * Buffer->Pitch);
	for (int32 Y = MinY; Y < MaxY; ++Y) {
		uint32 *Pixel = (uint32*) Row + MinX;
		for (int32 X = MinX; X < MaxX; ++X) {
#if 0
			if (Y==MinY || X==MinX || Y==MaxY-1 || X==MaxX-1)
			*Pixel++ = ColorBlue;
			else
#endif
			if (Filled) {
				*Pixel++ = PixelColor;
			} else {
				if (Y <= MinY + 1 || X <= MinX + 1 || Y >= MaxY - 2 || X >= MaxX - 2) {
					*Pixel++ = PixelColor;
				} else {
					Pixel++;
				}

			}

		}
		Row += Buffer->Pitch;
	}

}
inline v3 SampleEnvironmentMap(v2 ScreenSpaceUV, v3 SampleDirection, real32 Roughness, environment_map *Map,
		real32 DistanceFromMapInZ) {
	uint32 LodIndex = (uint32) Roughness * (real32) (ArrayCount(Map->LOD) - 1) + 0.5f;
	Assert(LodIndex < ArrayCount(Map->LOD));
	loaded_bitmap *LOD = Map->LOD + LodIndex;

	real32 UVsPerMeter = 0.01f;
	real32 C = (UVsPerMeter * DistanceFromMapInZ) / SampleDirection.y;
	v2 Offset = C * V2(SampleDirection.x, SampleDirection.z);

	v2 UV = Offset + ScreenSpaceUV;

	UV.x = Clamp01(UV.x);
	UV.y = Clamp01(UV.y);

	real32 tX = ((UV.x * (real32) (LOD->Width - 2)));
	real32 tY = ((UV.y * (real32) (LOD->Height - 2)));

	/*
	 real32 tX = LOD->Width/2 + SampleDirection.x*(real32)(LOD->Width/2);
	 real32 tY = LOD->Height/2 + SampleDirection.y*(real32)(LOD->Height/2);
	 */

	int32 x = (int32) tX;
	int32 y = (int32) tY;

	real32 fX = tX - (real32) x;
	real32 fY = tY - (real32) y;
#if 0
	uint8 *TexelPtr = ((uint8 *)LOD->Memory) + y*LOD->Pitch + x*sizeof(uint32);
	*(uint32 *) TexelPtr = 0xFFFFFFFF;
#endif
	bilinear_sample Sample = BilinearSample(LOD, x, y);

	v3 Result = BilinearBlend(Sample, fX, fY).xyz;

	return (Result);
}

static void DrawRectangleSlowly(loaded_bitmap *Buffer, v2 Origin, v2 XAxis, v2 YAxis, v4 Color, loaded_bitmap *Texture,
		loaded_bitmap *NormalMap, environment_map *Top, environment_map *Middle, environment_map *Bottom,
		real32 PixelsToMeters) {

	Color.rgb *= Color.a;

	int WidthMax = (Buffer->Width - 1);
	int HeightMax = (Buffer->Height - 1);

	real32 InvWidthMax = 1.0f / (real32) WidthMax;
	real32 InvHeightMax = 1.0f / (real32) HeightMax;

	real32 OriginZ = 0.0f;
	real32 OriginY = (Origin + 0.5f * XAxis + 0.5f * YAxis).y;
	real32 FixedCastY = InvHeightMax * OriginY;

	v2 P[4] = { Origin, Origin + XAxis, Origin + XAxis + YAxis, Origin + YAxis };
	int YMin = HeightMax;
	int YMax = 0;
	int XMin = WidthMax;
	int XMax = 0;

	for (int PIndex = 0; PIndex < 4; PIndex++) {
		v2 TestP = P[PIndex];
		int FloorX = FloorReal32ToInt32(TestP.x);
		int CeilX = CeilReal32ToInt32(TestP.x);

		int FloorY = FloorReal32ToInt32(TestP.y);
		int CeilY = CeilReal32ToInt32(TestP.y);

		if (YMin > FloorY) {
			YMin = FloorY;
		}
		if (YMax < CeilY) {
			YMax = CeilY;
		}
		if (XMin > FloorX) {
			XMin = FloorX;
		}
		if (XMax < CeilX) {
			XMax = CeilX;
		}
	}

	if (XMin < 0)
		XMin = 0;
	if (YMin < 0)
		YMin = 0;
	if (XMax > WidthMax)
		XMax = WidthMax;
	if (YMax > HeightMax)
		YMax = HeightMax;

	real32 InvXAxisLengthSq = 1.0f / LengthSq(XAxis);
	real32 InvYAxisLengthSq = 1.0f / LengthSq(YAxis);
	real32 YAxisLength = Length(YAxis);
	real32 XAxisLength = Length(XAxis);
	v2 NXAxis = (YAxisLength / XAxisLength) * XAxis;
	v2 NYAxis = (XAxisLength / YAxisLength) * YAxis;

	real32 NZScale = 0.5f * (XAxisLength + YAxisLength);

	uint8 *Row = (uint8*) Buffer->Memory + YMin * Buffer->Pitch;
	for (int32 Y = YMin; Y < YMax; ++Y) {
		uint32 *Pixel = (uint32*) Row + XMin;
		for (int32 X = XMin; X < XMax; ++X) {

			v2 PixelP = V2i(X, Y);
			v2 d = PixelP - Origin;

			real32 Edge0 = Inner(d, -YAxis);
			real32 Edge1 = Inner(d - XAxis, XAxis);
			real32 Edge2 = Inner(d - XAxis - YAxis, YAxis);
			real32 Edge3 = Inner(d - YAxis, -XAxis);

			if (Edge0 < 0 && Edge1 < 0 && Edge2 < 0 && Edge3 < 0) {

				//Fixed value for Y, as the real Y is used for height calc
				v2 ScreenSpaceUV = { InvWidthMax * (real32) X, FixedCastY };

				real32 ZDiff = PixelsToMeters * ((real32) Y - OriginY);

				real32 u = InvXAxisLengthSq * Inner(d, XAxis);
				real32 v = InvYAxisLengthSq * Inner(d, YAxis);
#if 0
				Assert(u>=0.0f && u<=1.0f);
				Assert(v>=0.0f && v<=1.0f);
#endif
				real32 tX = u * (real32) (Texture->Width - 2); //todo replace this jhack
				real32 tY = v * (real32) (Texture->Height - 2);

				int32 x = (int32) tX;
				int32 y = (int32) tY;

				real32 fX = tX - (real32) x;
				real32 fY = tY - (real32) y;

				Assert(x <= Texture->Width);
				Assert(y <= Texture->Height);

				bilinear_sample TexelSample = BilinearSample(Texture, x, y);

				v4 Texel = BilinearBlend(TexelSample, fX, fY);

				if (NormalMap) {
					uint8* NormalPtr = (uint8*) NormalMap->Memory + (y * NormalMap->Pitch) + x * sizeof(uint32);
					uint32 NormalPtrA = *(uint32*) (NormalPtr);
					uint32 NormalPtrB = *(uint32*) (NormalPtr + sizeof(uint32));
					uint32 NormalPtrC = *(uint32*) (NormalPtr + NormalMap->Pitch);
					uint32 NormalPtrD = *(uint32*) (NormalPtr + NormalMap->Pitch + sizeof(uint32));

					v4 NormalA = Create4x8(NormalPtrA);
					v4 NormalB = Create4x8(NormalPtrB);
					v4 NormalC = Create4x8(NormalPtrC);
					v4 NormalD = Create4x8(NormalPtrD);

					v4 Normal = Lerp(Lerp(NormalA, fX, NormalB), fY, Lerp(NormalC, fX, NormalD));

					Normal = UnscaleAndBiasNormal(Normal);

					//rotate normals

					Normal.xy = Normal.x * NXAxis + Normal.y * NYAxis;
					Normal.z *= NZScale;

					//Normalize
					Normal.xyz = Normalize(Normal.xyz);
					//Note we always assume the eye to be [0,0,1]
					// v3 EyeVector = {0,0,1}; //Straight up into the screen (2D)
					//this is just a simplified version of reflection -e +2e^T N N

					v3 BounceDirection = 2.0f * Normal.z * Normal.xyz;
					BounceDirection.z -= 1.0f;

					BounceDirection.z = -BounceDirection.z;

#if 1
					environment_map *FarMap = 0;
					real32 Pz = OriginZ + ZDiff;
					real32 MapZ = 1.0f;
					real32 tEnvMap = BounceDirection.y;
					real32 tFarMap = 0.0f;
					if (tEnvMap < -0.5f) {
						FarMap = Bottom;
						tFarMap = -1.0f - 2.0f * tEnvMap;
					} else if (tEnvMap > 0.5f) {
						FarMap = Top;
						tFarMap = 2.0f * (tEnvMap - 0.5f);
					}

					tFarMap *= tFarMap;

					v3 LightColor = { 0, 0, 0 }; // NO Middlemap//SampleEnvironmentMap(ScreenSpaceUV, Normal.xyz, Normal.w, Middle);
					if (FarMap) {

						real32 DistanceFromMapInZ = FarMap->Pz - Pz;
						v3 FarMapColor = SampleEnvironmentMap(ScreenSpaceUV, BounceDirection, Normal.w, FarMap,
																DistanceFromMapInZ);
						LightColor = Lerp(LightColor, tFarMap, FarMapColor);
					}

					Texel.rgb = Texel.rgb + Texel.a * LightColor;
#else
					Texel.rgb = V3(0.5f,0.5f,0.5f) + 0.5f*Normal.rgb;
					Texel.a = 1.0f;
#endif
				}
				Texel = Hadamard(Texel, Color);
				Texel.r = Clamp01(Texel.r);
				Texel.g = Clamp01(Texel.g);
				Texel.b = Clamp01(Texel.b);

				v4 Dest = Create4x8(*Pixel);

				Dest = SRGB255ToLinear1(Dest);
				v4 Blended = (1.0f - Texel.a) * Dest + Texel;

				v4 Blended255 = Linear1ToSRGB255(Blended);

				*Pixel = (((uint32) (Blended255.a + 0.5f) << 24) | ((uint32) (Blended255.r + 0.5f) << 16)
						| ((uint32) (Blended255.g + 0.5f) << 8) | ((uint32) (Blended255.b + 0.5f) << 0));

			}
			++Pixel;

		}
		Row += Buffer->Pitch;
	}

}

internal void DrawBitmap(loaded_bitmap *Buffer, loaded_bitmap *BitMap, real32 RealX, real32 RealY, v4 Color) {
	int32 MinX = RoundReal32ToInt32(RealX);
	int32 MinY = RoundReal32ToInt32(RealY);
	int32 MaxX = RoundReal32ToInt32(RealX + (real32) BitMap->Width);
	int32 MaxY = RoundReal32ToInt32(RealY + (real32) BitMap->Height);

	int32 SourceOffsetX = 0;
	if (MinX < 0) {
		SourceOffsetX -= MinX;
		MinX = 0;
	}
	int32 SourceOffsetY = 0;
	if (MinY < 0) {
		SourceOffsetY -= MinY;
		MinY = 0;
	}
	if (MaxX > (int32) Buffer->Width)
		MaxX = Buffer->Width;
	if (MaxY > (int32) Buffer->Height)
		MaxY = Buffer->Height;

	int32 BytesPerPixel = BITMAP_BYTES_PER_PIXEL;
	uint8* SourceRow = (uint8 *) BitMap->Memory + SourceOffsetY * BitMap->Pitch + BytesPerPixel * SourceOffsetX;
	uint8* DestRow = (uint8*) (Buffer->Memory) + (MinX * BITMAP_BYTES_PER_PIXEL) + (MinY * Buffer->Pitch);

	for (int32 Y = MinY; Y < MaxY; ++Y) {
		uint32* Dest = (uint32*) (DestRow);
		uint32* Source = (uint32*) SourceRow;
		for (int32 X = MinX; X < MaxX; ++X) {

			real32 SA = (real32) ((*Source >> 24) & 0xFF);
			real32 RSA = (SA / 255.0f) * Color.a;
			real32 SR = Color.a * (real32) ((*Source >> 16) & 0xFF);
			real32 SG = Color.a * (real32) ((*Source >> 8) & 0xFF);
			real32 SB = Color.a * (real32) ((*Source >> 0) & 0xFF);

			real32 DA = (real32) ((*Dest >> 24) & 0xFF);
			real32 DR = (real32) ((*Dest >> 16) & 0xFF);
			real32 DG = (real32) ((*Dest >> 8) & 0xFF);
			real32 DB = (real32) ((*Dest >> 0) & 0xFF);
			real32 RDA = (DA / 255.0f);

			real32 InvRSa = (1.0f - RSA);
			real32 A = 255.0f * (RSA + RDA - (RSA * RDA)); //Premultiplied alpha
			real32 R = InvRSa * DR + SR;
			real32 G = InvRSa * DG + SG;
			real32 B = InvRSa * DB + SB;

			*Dest = (((uint32) (A + 0.5f) << 24) | ((uint32) (R + 0.5f) << 16) | ((uint32) (G + 0.5f) << 8)
					| ((uint32) (B + 0.5f) << 0));
			Dest++;
			Source++;
		}
		DestRow += Buffer->Pitch;
		SourceRow += BitMap->Pitch;
	}
}

struct entity_basis_p_result {
	v2 P;
	real32 Scale;
	bool32 Valid;
};

inline entity_basis_p_result GetRenderEntityBasisP(render_group *RenderGroup, v2 ScreenDim,
		render_entry_base *EntityBasis) {


	entity_basis_p_result Result = { };

	v2 ScreenCenter = 0.5f * ScreenDim;

	v3 EntityBaseP = EntityBasis->Basis->P; //GetEntityGroundPoint(Entity); //Entity->P - V3(0,0,0.5f*Entity->Dim.z);


	real32 DistanceToPz = RenderGroup->RenderCamera.DistanceAboveGround - EntityBaseP.z;

	//real32 ZFudge = (1.0f + 0.0015f * EntityBaseP.z);

	v3 RawXY = V3(EntityBaseP.xy + EntityBasis->Offset.xy,1.0f);

	real32 NearClipPlane =  0.2f;
	if (DistanceToPz > NearClipPlane) {
		v3 ProjectedXY = (1.0f / DistanceToPz) * (RenderGroup->GameCamera.FocalLength * RawXY );

		Result.P = ScreenCenter + RenderGroup->MetersToPixels * ProjectedXY.xy; //+ V2(0, EntityBaseP.z + EntityBasis->Offset.z);
		Result.Scale = RenderGroup->MetersToPixels * ProjectedXY.z;
		Result.Valid = true;
	}

	return Result;

}

internal void RenderGroupToOutput(render_group *RenderGroup, loaded_bitmap *OutputTarget) {

	v2 ScreenDim = { (real32) OutputTarget->Width, (real32) OutputTarget->Height };
	//real32 MetersToPixels = ScreenDim.x / 30.0f;
	real32 PixelsToMeters = 1.0f / RenderGroup->MetersToPixels;

	for (uint32 BaseAddress = 0; BaseAddress < RenderGroup->PushBufferSize;) {
		render_group_entry_header *Header = (render_group_entry_header*) (RenderGroup->PushBufferBase + BaseAddress);
		void* Data = (uint8 *) Header + sizeof(*Header);
		BaseAddress += sizeof(*Header);
		switch (Header->Type) {
			case RenderGroupEntryType_render_entry_clear: {
				render_entry_clear *Entry = (render_entry_clear *) Data;
				BaseAddress += sizeof(*Entry);

				DrawRectangle(OutputTarget, V2(0, 0), V2(OutputTarget->Width, OutputTarget->Height), Entry->Color,
								true);
			}
				break;

			case RenderGroupEntryType_render_entry_coordinate_system: {
				render_entry_coordinate_system *Entry = (render_entry_coordinate_system *) Data;
				BaseAddress += sizeof(*Entry);

				v2 Dim = { 4, 4 };
				v2 P = Entry->Origin;
				DrawRectangle(OutputTarget, P - Dim, P + Dim, V4(1.0f, 1.0f, 0.0f, 1.0f), true);

				P = Entry->Origin + Entry->XAxis;
				DrawRectangle(OutputTarget, P - Dim, P + Dim, V4(1.0f, 1.0f, 0.0f, 1.0f), true);

				P = Entry->Origin + Entry->YAxis;
				DrawRectangle(OutputTarget, P - Dim, P + Dim, V4(1.0f, 1.0f, 0.0f, 1.0f), true);

				P = Entry->Origin + Entry->YAxis + Entry->XAxis;
				DrawRectangle(OutputTarget, P - Dim, P + Dim, V4(1.0f, 1.0f, 0.0f, 1.0f), true);

				P = Entry->Origin;
				DrawRectangleSlowly(OutputTarget, Entry->Origin, Entry->XAxis, Entry->YAxis, Entry->Color,
									Entry->Texture, Entry->NormalMap, Entry->Top, Entry->Middle, Entry->Bottom,
									PixelsToMeters);

#if 0
				for (uint32 PIndex = 0; PIndex < ArrayCount(Entry->Points); ++PIndex) {
					v2 P = Entry->Points[PIndex];
					P = Entry->Origin + P.x * Entry->XAxis + P.y * Entry->YAxis;
					DrawRectangle(OutputTarget, P - Dim, P + Dim, Entry->Color.r, Entry->Color.g, Entry->Color.b, true);
				}
#endif
			}
				break;
			case RenderGroupEntryType_render_entry_bitmap: {
				render_entry_bitmap *Entry = (render_entry_bitmap *) Data;
				BaseAddress += sizeof(*Entry);
				entity_basis_p_result Basis = GetRenderEntityBasisP(RenderGroup, ScreenDim, &Entry->EntityBasis);
#if 0

				Assert(Entry->Bitmap);
				DrawBitmap(OutputTarget, Entry->Bitmap, P.x, P.y, Entry->Color);
#else
				DrawRectangleSlowly(OutputTarget, Basis.P, Basis.Scale * V2(Entry->Size.x, 0),
									Basis.Scale * V2(0, Entry->Size.y), Entry->Color, Entry->Bitmap, 0, 0, 0,
									0, PixelsToMeters);
#endif

			}
				break;
			case RenderGroupEntryType_render_entry_rectangle: {
				render_entry_rectangle *Entry = (render_entry_rectangle *) Data;
				BaseAddress += sizeof(*Entry);

				entity_basis_p_result Basis = GetRenderEntityBasisP(RenderGroup, ScreenDim, &Entry->EntityBasis);

				DrawRectangle(OutputTarget, Basis.P, Basis.P + Basis.Scale * Entry->Dim, Entry->Color, Entry->Filled);

			}
				break;
				InvalidDefaultCase;
		}

	}
}

inline v2 Unproject(render_group *Group, v2 ProjectedXY, real32 AtDistanceFromCamera) {
	v2 WorldXY = (AtDistanceFromCamera / Group->GameCamera.FocalLength) * ProjectedXY;
	return WorldXY;
}

inline rectangle2 GetCameraRectangleAtDistance(render_group *Group, real32 DistanceFromCamera) {

	rectangle2 Result;

	v2 RawXY = Unproject(Group, Group->MonitorHalfDimInMeters, DistanceFromCamera);

	Result = RectCenterHalfDim(V2(0,0), RawXY);

	return Result;
}

inline rectangle2 GetCameraRectangleAtTarget(render_group *Group) {
	return GetCameraRectangleAtDistance(Group, Group->GameCamera.DistanceAboveGround);
}
