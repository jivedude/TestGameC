/*
 * GameWorld_render_group.cpp
 *
 *  Created on: Sep 16, 2015
 *      Author: jvanbro
 */

#include "GameWorld_render_group.h"

internal render_group *
AllocateRenderGroup(memory_arena *Arena, uint32 MaxPushBufferSize, real32 MetersToPixels) {
	render_group *Result = PushStruct(Arena, render_group);
	Result->PushBufferBase = (uint8 *) PushSize(Arena, MaxPushBufferSize);

	Result->DefaultBasis = PushStruct(Arena, render_basis);
	Result->DefaultBasis->P = V3(0, 0, 0);
	Result->MetersToPixels = MetersToPixels;

	Result->MaxPushBufferSize = MaxPushBufferSize;
	Result->PushBufferSize = 0;

	return (Result);
}

#define PushRenderElement(Group, type) (type *) PushRenderElement_(Group,sizeof(type), RenderGroupEntryType_##type)

inline void* PushRenderElement_(render_group *Group, uint32 Size, render_group_entry_type Type) {
	void* Result = 0;

	Size += sizeof(render_group_entry_header);
	if ((Group->PushBufferSize + Size) < Group->MaxPushBufferSize) {
		render_group_entry_header *Header = (render_group_entry_header *) (Group->PushBufferBase + Group->PushBufferSize);
		Group->PushBufferSize += Size;
		Header->Type = Type;
		Result = Header+1;

	} else {
		InvalidCodePath; //not enough mem
	}
	return Result;

}

inline void PushPiece(render_group *Group, loaded_bitmap *Bitmap, v2 Offset, real32 OffsetZ, v2 Align, v4 Color,
		real32 EntityZC) {

	render_entry_bitmap *Piece = (render_entry_bitmap *) PushRenderElement(Group, render_entry_bitmap);
	Piece->EntityBasis.Basis = Group->DefaultBasis;
	Piece->Bitmap = Bitmap;
	Piece->A = Color.a;
	Piece->EntityBasis.Offset = Group->MetersToPixels * V2(Offset.x, -Offset.y) - Align;
	Piece->EntityBasis.OffsetZ = OffsetZ;
	Piece->EntityBasis.EntityZC = EntityZC;

}

inline void PushBitmap(render_group *Group, loaded_bitmap *Bitmap, v2 Offset, real32 OffsetZ, v2 Align, real32 Alpha =
		1.0f, real32 EntityZC = 1.0f) {

	PushPiece(Group, Bitmap, Offset, OffsetZ, Align, V4(1.0f, 1.0f, 1.0f, Alpha), EntityZC);
}

inline void PushRect(render_group *Group, v2 Offset, real32 OffsetZ, v2 Dim, v4 Color, bool32 Filled = true,
		real32 EntityZC = 1.0f) {

	render_entry_rectangle *Piece = (render_entry_rectangle *) PushRenderElement(Group, render_entry_rectangle);

	v2 HalfDim = 0.5f * Group->MetersToPixels * Dim;
	Piece->EntityBasis.Basis = Group->DefaultBasis;
	Piece->EntityBasis.Offset = Group->MetersToPixels * V2(Offset.x, -Offset.y) - HalfDim; //+ V2(-HalfDim.x, HalfDim.y);
	Piece->EntityBasis.OffsetZ = OffsetZ;
	Piece->EntityBasis.EntityZC = EntityZC;
	Piece->R = Color.r;
	Piece->G = Color.g;
	Piece->B = Color.b;
	Piece->A = Color.a;
	Piece->Filled = Filled;
	Piece->Dim = Group->MetersToPixels * Dim;
}

inline void Clear(render_group *Group, v4 Color) {
	render_entry_clear *Entry = (render_entry_clear *) PushRenderElement(Group, render_entry_clear);
	Entry->Color = Color;
}

inline render_entry_coordinate_system* PushCoords(render_group *Group, v2 Origin, v2 XAxis, v2 YAxis, v4 Color, loaded_bitmap *Texture) {
	render_entry_coordinate_system *Entry = (render_entry_coordinate_system *) PushRenderElement(
			Group, render_entry_coordinate_system);
	if (Entry) {
		Entry->Origin = Origin;
		Entry->XAxis = XAxis;
		Entry->YAxis = YAxis;
		Entry->Color = Color;
		Entry->Texture = Texture;
	}
	return Entry;
}

static void DrawRectangle(loaded_bitmap *Buffer, v2 RealMin, v2 RealMax, real32 R, real32 G, real32 B, bool32 Filled =
		true) {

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
	real32 A = 1.0f;
	uint32 Color = (RoundReal32ToInt32(A * 255.0f) << 24) | (RoundReal32ToInt32(R * 255.0f) << 16)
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
				*Pixel++ = Color;
			} else {
				if (Y <= MinY + 1 || X <= MinX + 1 || Y >= MaxY - 2 || X >= MaxX - 2) {
					*Pixel++ = Color;
				} else {
					Pixel++;
				}

			}

		}
		Row += Buffer->Pitch;
	}

}

static void DrawRectangleSlowly(loaded_bitmap *Buffer, v2 Origin, v2 XAxis, v2 YAxis, v4 Color,
		loaded_bitmap *Texture) {

	//Color.rgb *= Color.a;

	v2 P[4] = { Origin, Origin + XAxis, Origin + XAxis + YAxis, Origin + YAxis };
	int YMin = Buffer->Height;
	int YMax = 0;
	int XMin = Buffer->Width;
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
	if (XMax > Buffer->Width - 1)
		XMin = Buffer->Width - 1;
	if (YMax > Buffer->Height - 1)
		YMin = Buffer->Height - 1;


	real32 InvXAxisLengthSq = 1.0f / LengthSq(XAxis);
	real32 InvYAxisLengthSq = 1.0f / LengthSq(YAxis);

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
				real32 u = InvXAxisLengthSq * Inner(d ,XAxis);
				real32 v = InvYAxisLengthSq * Inner(d, YAxis);
#if 0
				Assert(u>=0.0f && u<=1.0f);
				Assert(v>=0.0f && v<=1.0f);
#endif
				real32 tX = u * (real32)(Texture->Width - 2); //todo replace this jhack
				real32 tY = v * (real32)(Texture->Height - 2);

				int32 x = (int32)tX;
				int32 y = (int32)tY;

				real32 fX = tX - (real32)x;
				real32 fY = tY - (real32)y;


				Assert(x<= Texture->Width);
				Assert(y<= Texture->Height);

				uint8* TexelPtr = (uint8*)Texture->Memory + (y*Texture->Pitch) + x*sizeof(uint32);
				uint32 TexelPtrA= *(uint32*)(TexelPtr);
				uint32 TexelPtrB= *(uint32*)(TexelPtr + sizeof(uint32));
				uint32 TexelPtrC= *(uint32*)(TexelPtr + Texture->Pitch);
				uint32 TexelPtrD= *(uint32*)(TexelPtr+ Texture->Pitch + sizeof(uint32));


				v4 TexelA = {(real32) ((TexelPtrA >> 16) & 0xFF), (real32) ((TexelPtrA >> 8) & 0xFF), (real32) ((TexelPtrA >> 0) & 0xFF), (real32) ((TexelPtrA >> 24) & 0xFF)};
				v4 TexelB = {(real32) ((TexelPtrB >> 16) & 0xFF), (real32) ((TexelPtrB >> 8) & 0xFF), (real32) ((TexelPtrB >> 0) & 0xFF), (real32) ((TexelPtrB >> 24) & 0xFF)};
				v4 TexelC = {(real32) ((TexelPtrC >> 16) & 0xFF), (real32) ((TexelPtrC >> 8) & 0xFF), (real32) ((TexelPtrC >> 0) & 0xFF), (real32) ((TexelPtrC >> 24) & 0xFF)};
				v4 TexelD = {(real32) ((TexelPtrD >> 16) & 0xFF), (real32) ((TexelPtrD >> 8) & 0xFF), (real32) ((TexelPtrD >> 0) & 0xFF), (real32) ((TexelPtrD >> 24) & 0xFF)};

				v4 Texel = Lerp(Lerp(TexelA,fX, TexelB),fY, Lerp(TexelC,fX,TexelD));

				real32 SR = Texel.r;
				real32 SG = Texel.g;
				real32 SB = Texel.b;
				real32 SA = Texel.a;

				real32 CAlpha = Color.a;

				real32 RSA = (SA / 255.0f) * CAlpha;

				real32 DA = (real32) ((*Pixel >> 24) & 0xFF);
				real32 DR = (real32) ((*Pixel >> 16) & 0xFF);
				real32 DG = (real32) ((*Pixel >> 8) & 0xFF);
				real32 DB = (real32) ((*Pixel >> 0) & 0xFF);
				real32 RDA = (DA / 255.0f);

				real32 InvRSa = (1.0f - RSA);
				real32 A = 255.0f * (RSA + RDA - (RSA * RDA)); //Premultiplied alpha
				real32 R = InvRSa * DR + (( Color.r*(SR / 255.0f))*255.0f);
				real32 G = InvRSa * DG + (( Color.g*(SG/ 255.0f))*255.0f);
				real32 B = InvRSa * DB + (( Color.b*(SB/ 255.0f))*255.0f);

				*Pixel = (((uint32) (A + 0.5f) << 24) | ((uint32) (R + 0.5f) << 16) | ((uint32) (G + 0.5f) << 8)
						| ((uint32) (B + 0.5f) << 0));



			}
			++Pixel;

		}
		Row += Buffer->Pitch;
	}

}

internal void DrawBitmap(loaded_bitmap *Buffer, loaded_bitmap *BitMap, real32 RealX, real32 RealY,
		real32 CAlpha = 1.0f) {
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
			real32 RSA = (SA / 255.0f) * CAlpha;
			real32 SR = CAlpha * (real32) ((*Source >> 16) & 0xFF);
			real32 SG = CAlpha * (real32) ((*Source >> 8) & 0xFF);
			real32 SB = CAlpha * (real32) ((*Source >> 0) & 0xFF);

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

inline v2 GetRenderEntityBasisP(render_group *RenderGroup, v2 ScreenCenter, render_entry_base *EntityBasis) {
	v3 EntityBaseP = EntityBasis->Basis->P; //GetEntityGroundPoint(Entity); //Entity->P - V3(0,0,0.5f*Entity->Dim.z);
	real32 ZFudge = (1.0f + 0.1f * EntityBaseP.z + EntityBasis->OffsetZ);

	real32 EntityGroundPointX = ScreenCenter.x + RenderGroup->MetersToPixels * ZFudge * EntityBaseP.x;
	real32 EntityGroundPointY = ScreenCenter.y - RenderGroup->MetersToPixels * ZFudge * EntityBaseP.y;
	real32 EntityZ = -RenderGroup->MetersToPixels * EntityBaseP.z;

	v2 Center = { EntityGroundPointX + EntityBasis->Offset.x, EntityGroundPointY + EntityBasis->Offset.y
			+ EntityBasis->EntityZC * EntityZ };

	return Center;

}

internal void RenderGroupToOutput(render_group *RenderGroup, loaded_bitmap *OutputTarget) {
	v2 ScreenCenter = { 0.5f * (real32) OutputTarget->Width, 0.5f * (real32) OutputTarget->Height };

	for (uint32 BaseAddress = 0; BaseAddress < RenderGroup->PushBufferSize;) {
		render_group_entry_header *Header = (render_group_entry_header*) (RenderGroup->PushBufferBase + BaseAddress);
		void* Data = (uint8 *)Header + sizeof(*Header);
		BaseAddress+=sizeof(*Header);
		switch (Header->Type) {
			case RenderGroupEntryType_render_entry_clear: {
				render_entry_clear *Entry = (render_entry_clear *) Data;
				BaseAddress += sizeof(*Entry);

				DrawRectangle(OutputTarget, V2(0, 0), V2(OutputTarget->Width, OutputTarget->Height), Entry->Color.r,
								Entry->Color.g, Entry->Color.b, true);
			}
				break;

			case RenderGroupEntryType_render_entry_coordinate_system: {
				render_entry_coordinate_system *Entry = (render_entry_coordinate_system *) Data;
				BaseAddress += sizeof(*Entry);

				v2 Dim = { 4, 4 };
				v2 P = Entry->Origin;
				DrawRectangle(OutputTarget, P - Dim, P + Dim, 1.0f, 1.0f, 0.0f, true);

				P = Entry->Origin + Entry->XAxis;
				DrawRectangle(OutputTarget, P - Dim, P + Dim, 1.0f, 1.0f, 0.0f, true);

				P = Entry->Origin + Entry->YAxis;
				DrawRectangle(OutputTarget, P - Dim, P + Dim, 1.0f, 1.0f, 0.0f, true);

				P = Entry->Origin + Entry->YAxis + Entry->XAxis;
				DrawRectangle(OutputTarget, P - Dim, P + Dim, 1.0f, 1.0f, 0.0f, true);

				P = Entry->Origin;
				DrawRectangleSlowly(OutputTarget, Entry->Origin, Entry->XAxis, Entry->YAxis, Entry->Color, Entry->Texture);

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

				v2 P = GetRenderEntityBasisP(RenderGroup, ScreenCenter, &Entry->EntityBasis);

				Assert(Entry->Bitmap);
#if 0
				DrawBitmap(OutputTarget, Entry->Bitmap, P.x, P.y, Entry->A);
#endif
			}
				break;
			case RenderGroupEntryType_render_entry_rectangle: {
				render_entry_rectangle *Entry = (render_entry_rectangle *) Data;
				BaseAddress += sizeof(*Entry);

				v2 P = GetRenderEntityBasisP(RenderGroup, ScreenCenter, &Entry->EntityBasis);

				DrawRectangle(OutputTarget, P, P + Entry->Dim, Entry->R, Entry->G, Entry->B, Entry->Filled);

			}
				break;
				InvalidDefaultCase;
		}

	}
}
