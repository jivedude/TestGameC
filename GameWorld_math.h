/*
 * GameWorld_math.h
 *
 *  Created on: Aug 22, 2015
 *      Author: jvanbro
 */

#ifndef GAMEWORLD_MATH_H_
#define GAMEWORLD_MATH_H_

struct v2 {
	real32 x, y;
};

union v3 {
	struct {
		real32 x, y, z;
	};
	struct {
		real32 r, g, b;
	};
	struct {
		v2 xy;
		real32 Ignored_;
	};
	real32 E[3];
};

union v4 {

	struct {
		union {
			struct {
				v3 rgb;
			};
			struct {
				real32 r,g,b;
			};

		};
		real32 a;
	};
	struct {
			union {
				struct {
					v3 xyz;
				};
				struct {
					real32 x,y,z;
				};

			};
			real32 w;
		};

	struct {
		v2 xy;
		real32 Ignored0_;
		real32 Ignored1_;
	};
	real32 E[4];
};



inline v2 V2(real32 A, real32 B) {
	v2 Result = {};
	Result.x = A;
	Result.y = B;
	return Result;
}

inline v2 V2i(int32 A,int32 B) {
	v2 Result = {(real32)A,(real32)B};
	return Result;
}

inline v2 V2i(uint32 A,uint32 B) {
	v2 Result = {(real32)A,(real32)B};
	return Result;
}

inline v3 V3(real32 A, real32 B, real32 C) {
	v3 Result = {};
	Result.x = A;
	Result.y = B;
	Result.z = C;
	return Result;
}


inline v3 V3(v2 XY, real32 C) {
	v3 Result = {};
	Result.xy = XY;
	Result.z = C;
	return Result;
}

inline v4 V4(real32 A, real32 B, real32 C, real32 D) {
	v4 Result = {};
	Result.x = A;
	Result.y = B;
	Result.z = C;
	Result.w = D;
	return Result;
}

//
// V2 Ops
//



inline v2 operator+(v2 A, v2 B) {
	v2 Result = { };
	Result.x = A.x + B.x;
	Result.y = A.y + B.y;
	return Result;
}

inline v2 & operator+=(v2 &A, v2 B) {
	A = A + B;
	return A;
}

inline v2 operator-(v2 A) {
	v2 Result = { };
	Result.x = -A.x ;
	Result.y = -A.y ;
	return Result;
}

inline v2 operator-(v2 A, v2 B) {
	v2 Result = { };
	Result.x = A.x - B.x;
	Result.y = A.y - B.y;
	return Result;
}

inline v2 operator*(real32 A, v2 B) {
	v2 Result = { };
	Result.x = A * B.x;
	Result.y = A * B.y;
	return Result;
}

inline v2 & operator*=(v2 &B, real32 A) {
	B = A * B;
	return B;
}

inline v2 operator*(v2 B, real32 A) {
	v2 Result = { };
	Result.x = A * B.x;
	Result.y = A * B.y;
	return Result;
}

inline v2 Hadamard(v2 A,v2 B) {
	v2 Result= {A.x * B.x, A.y * B.y};
	return Result;
}


inline real32 Inner(v2 A, v2 B) {
	real32 Result;
	Result = A.x * B.x + A.y * B.y;
	return Result;
}

//
// V3 Ops
//


inline v3 operator+(v3 A, v3 B) {
	v3 Result = { };
	Result.x = A.x + B.x;
	Result.y = A.y + B.y;
	Result.z = A.z + B.z;
	return Result;
}

inline v3 & operator+=(v3 &A, v3 B) {
	A = A + B;
	return A;
}

inline v3 operator-(v3 A) {
	v3 Result = { };
	Result.x = -A.x ;
	Result.y = -A.y ;
	Result.z = -A.z ;
	return Result;
}

inline v3 operator-(v3 A, v3 B) {
	v3 Result = { };
	Result.x = A.x - B.x;
	Result.y = A.y - B.y;
	Result.z = A.z - B.z;
	return Result;
}

inline v3 operator*(real32 A, v3 B) {
	v3 Result = { };
	Result.x = A * B.x;
	Result.y = A * B.y;
	Result.z = A * B.z;
	return Result;
}

inline v3 & operator*=(v3 &B, real32 A) {
	B = A * B;
	return B;
}

inline v3 operator*(v3 B, real32 A) {
	v3 Result = { };
	Result.x = A * B.x;
	Result.y = A * B.y;
	Result.z = A * B.z;
	return Result;
}

inline v3 Hadamard(v3 A,v3 B) {
	v3 Result= {A.x * B.x, A.y * B.y, A.z * B.z};
	return Result;
}


inline real32 Inner(v3 A, v3 B) {
	real32 Result;
	Result = A.x * B.x + A.y * B.y + A.z * B.z;
	return Result;
}

//get the length of a vector
inline real32 LengthSq(v3 A) {
	real32 Result = Inner(A, A);
	return Result;
}

inline real32 Length(v3 A) {
	real32 Result = SquareRoot(LengthSq(A));
	return Result;
}

inline v3
Normalize(v3 A)
{
    v3 Result = A * (1.0f / Length(A));

    return(Result);
}

//
// V4 Ops
//

inline v4 operator+(v4 A, v4 B) {
	v4 Result = { };
	Result.x = A.x + B.x;
	Result.y = A.y + B.y;
	Result.z = A.z + B.z;
	Result.w = A.w + B.w;
	return Result;
}

inline v4 & operator+=(v4 &A, v4 B) {
	A = A + B;
	return A;
}

inline v4 operator-(v4 A) {
	v4 Result = { };
	Result.x = -A.x ;
	Result.y = -A.y ;
	Result.z = -A.z ;
	Result.w = -A.w ;
	return Result;
}

inline v4 operator-(v4 A, v4 B) {
	v4 Result = { };
	Result.x = A.x - B.x;
	Result.y = A.y - B.y;
	Result.z = A.z - B.z;
	Result.w = A.w - B.w;
	return Result;
}

inline v4 operator*(real32 A, v4 B) {
	v4 Result = { };
	Result.x = A * B.x;
	Result.y = A * B.y;
	Result.z = A * B.z;
	Result.w = A * B.w;
	return Result;
}

inline v4 & operator*=(v4 &B, real32 A) {
	B = A * B;
	return B;
}

inline v4 operator*(v4 B, real32 A) {
	v4 Result = { };
	Result.x = A * B.x;
	Result.y = A * B.y;
	Result.z = A * B.z;
	Result.w = A * B.w;
	return Result;
}


inline v4 Hadamard(v4 A,v4 B) {
	v4 Result= {A.x * B.x, A.y * B.y, A.z * B.z, A.w * B.w};
	return Result;
}


inline real32 Inner(v4 A, v4 B) {
	real32 Result;
	Result = A.x * B.x + A.y * B.y + A.z * B.z + A.w + B.w;
	return Result;
}

inline v4 Lerp(v4 A, real32 t, v4 B) {
	v4 Result =  (1.0f -t)*A + t*B;
	return Result;
}

inline v4 ToV4(v3 xyz, real32 w) {
	v4 Result;
	Result.xyz = xyz;
	Result.w = w;
	return Result;
}
///
/// OTHER OPS
///



inline real32 Square(real32 A) {
	real32 Result;
	Result = A * A;
	return Result;
}

inline real32 Lerp(real32 A,real32 t,real32 B) {
	real32 Result =  (1.0f -t)*A + t*B;
	return Result;
}

inline v3
Lerp(v3 A, real32 t, v3 B)
{
    v3 Result = (1.0f - t)*A + t*B;

    return(Result);
}

inline real32 Clamp(real32 Min,real32 Value, real32 Max) {
	real32 Result = Value;
	if (Result < Min) {
		Result = Min;
	} else if (Result > Max) {
		Result = Max;
	}
	return Result;
}



inline real32 Clamp01(real32 Value) {
	return Clamp(0.0f,Value,1.0f);
}

inline real32 Clamp01MapToRange(real32 Min, real32 t, real32 Max) {
	real32 Result = 0.0f;
	real32 Range = Max - Min;
	if (Range != 0.0f ) {
		Result = Clamp01((t - Min) / Range);
	}

	return Result;
}

//get the length of a vector
inline real32 LengthSq(v2 A) {
	real32 Result = Inner(A, A);
	return Result;
}




inline real32 Length(v2 A) {
	real32 Result = SquareRoot(LengthSq(A));
	return Result;
}



inline v2 Clamp01(v2 Value) {
	v2 Result;
	Result.x = Clamp(0.0f,Value.x,1.0f);
	Result.y = Clamp(0.0f,Value.y,1.0f);

	return Result;
}


inline v3 Clamp01(v3 Value) {
	v3 Result;
	Result.x = Clamp(0.0f,Value.x,1.0f);
	Result.y = Clamp(0.0f,Value.y,1.0f);
	Result.z = Clamp(0.0f,Value.z,1.0f);

	return Result;
}


//
// Rectangle2
//

struct rectangle2 {
	v2 Min;
	v2 Max;
};

inline rectangle2 AddRadiusToRectangle(rectangle2 A, real32 RadiusW, real32 RadiusH) {
	rectangle2 Result ;
	Result.Min = A.Min - V2(RadiusW,RadiusH);
	Result.Max = A.Max + V2(RadiusW,RadiusH);
	return Result;
}

inline v2 GetMinCorner(rectangle2 Rect) {
	v2 Result = Rect.Min;
	return Result;
}

inline v2 GetMaxCorner(rectangle2 Rect) {
	v2 Result = Rect.Max;
	return Result;
}

inline v2 GetCenter(rectangle2 Rect) {
	v2 Result = 0.5f * (Rect.Min + Rect.Max);
	return Result;
}

inline rectangle2 RectMinMax(v2 Min,v2 Max) {
	rectangle2 Result = {};
	Result.Min = Min;
	Result.Max = Max;
	return Result;
}

inline rectangle2 RectCenterHalfDim(v2 Center,v2 HalfDim) {
	rectangle2 Result = {};
	Result.Min = Center - HalfDim;
	Result.Max = Center + HalfDim;
	return Result;
}


inline rectangle2 RectCenterDim(v2 Center,v2 Dim) {
	return RectCenterHalfDim(Center,Dim*0.5f);
}

inline v2 GetDim(rectangle2 Rect) {
	v2 Result = Rect.Max - Rect.Min;

	return Result;
}

inline bool32 IsInRectangle(rectangle2 Rect,v2 Test) {
	bool32 Result = ((Test.x >= Rect.Min.x) &&
					(Test.x < Rect.Max.x) &&
					(Test.y >= Rect.Min.y)&&
					(Test.y < Rect.Max.y));
	return Result;
}

//
// Rectangle 3
//

struct rectangle3 {
	v3 Min;
	v3 Max;
};

inline rectangle3 AddRadiusToRectangle(rectangle3 A, real32 RadiusW, real32 RadiusH,real32 RadiusZ) {
	rectangle3 Result ;
	Result.Min = A.Min - V3(RadiusW,RadiusH,RadiusZ);
	Result.Max = A.Max + V3(RadiusW,RadiusH,RadiusZ);
	return Result;
}


inline rectangle3 AddRadiusToRectangle(rectangle3 A, v3 Radius) {
	rectangle3 Result ;
	Result.Min = A.Min - Radius;
	Result.Max = A.Max + Radius;
	return Result;
}

inline v3 GetMinCorner(rectangle3 Rect) {
	v3 Result = Rect.Min;
	return Result;
}

inline v3 GetMaxCorner(rectangle3 Rect) {
	v3 Result = Rect.Max;
	return Result;
}

inline v3 GetCenter(rectangle3 Rect) {
	v3 Result = 0.5f * (Rect.Min + Rect.Max);
	return Result;
}

inline rectangle3 RectMinMax(v3 Min,v3 Max) {
	rectangle3 Result = {};
	Result.Min = Min;
	Result.Max = Max;
	return Result;
}

inline rectangle3 RectCenterHalfDim(v3 Center,v3 HalfDim) {
	rectangle3 Result = {};
	Result.Min = Center - HalfDim;
	Result.Max = Center + HalfDim;
	return Result;
}


inline rectangle3 RectCenterDim(v3 Center,v3 Dim) {
	return RectCenterHalfDim(Center,Dim*0.5f);
}

inline bool32 IsInRectangle(rectangle3 Rect,v3 Test) {
	bool32 Result = ((Test.x >= Rect.Min.x) &&
					(Test.x < Rect.Max.x) &&
					(Test.y >= Rect.Min.y)&&
					(Test.y < Rect.Max.y) &&
					(Test.z >= Rect.Min.z)&&
					(Test.z < Rect.Max.z));
	return Result;
}


inline bool32 RectanglesIntersect(rectangle3 A, rectangle3 B) {
	bool32 Result = !((B.Max.x <= A.Min.x) ||
					(B.Min.x >= A.Max.x) ||
					(B.Max.y <= A.Min.y) ||
					(B.Min.y >= A.Max.y) ||
					(B.Max.z <= A.Min.z) ||
					(B.Min.z >= A.Max.z) ); //Operator overloading < and > ?
	return Result;
}

inline rectangle3 Offset(rectangle3 A, v3 Offset) {
	rectangle3 Result;

	Result.Min = A.Min + Offset;
	Result.Max = A.Max + Offset;

	return Result;
}


inline v3 GetDim(rectangle3 Rect) {
	v3 Result = Rect.Max - Rect.Min;
	return Result;
}


inline real32
SafeRatioN(real32 Numerator, real32 Divisor,real32 N) {
	real32 Result = N;
	if (Divisor != 0.0f) {
		Result = Numerator / Divisor;
	}

	return Result;
}
inline real32
SafeRatio0(real32 Numerator, real32 Divisor) {
	return SafeRatioN(Numerator,Divisor,0.0f);

}

inline real32
SafeRatio1(real32 Numerator, real32 Divisor) {
	return SafeRatioN(Numerator,Divisor,1.0f);

}

inline v2
GetBarycentric(rectangle2 Rect, v2 P) {
	v2 Result ;
	Result.x = SafeRatio0((P.x - Rect.Min.x) , (Rect.Max.x - Rect.Min.x) );
	Result.y = SafeRatio0((P.y - Rect.Min.y) , (Rect.Max.y - Rect.Min.y) );

	return Result;
}


inline v3
GetBarycentric(rectangle3 Rect, v3 P) {
	v3 Result ;
	Result.x = SafeRatio0((P.x - Rect.Min.x) , (Rect.Max.x - Rect.Min.x) );
	Result.y = SafeRatio0((P.y - Rect.Min.y) , (Rect.Max.y - Rect.Min.y) );
	Result.z = SafeRatio0((P.z - Rect.Min.z) , (Rect.Max.z - Rect.Min.z) );
	return Result;
}

inline v2 Perp(v2 A) {
	v2 Result = {-(A.y),A.x};
	return Result;
}



#endif /* GAMEWORLD_MATH_H_ */
