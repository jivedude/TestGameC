/*
 * GameWorld_math.h
 *
 *  Created on: Aug 22, 2015
 *      Author: jvanbro
 */

#ifndef GAMEWORLD_MATH_H_
#define GAMEWORLD_MATH_H_

struct v2 {
	real32 X, Y;
};

union v3 {
	struct {
		real32 X, Y, Z;
	};
	struct {
		real32 R, G, B;
	};
	struct {
		v2 XY;
		real32 Ignored_;
	};
	real32 E[3];
};

union v4 {
	struct {
		real32 X, Y, Z, W;
	};
	struct {
		real32 R, G, B, A;
	};
	real32 E[4];
};



inline v2 V2(real32 A, real32 B) {
	v2 Result = {};
	Result.X = A;
	Result.Y = B;
	return Result;
}

inline v3 V3(real32 A, real32 B, real32 C) {
	v3 Result = {};
	Result.X = A;
	Result.Y = B;
	Result.Z = C;
	return Result;
}


inline v3 V3(v2 XY, real32 C) {
	v3 Result = {};
	Result.XY = XY;
	Result.Z = C;
	return Result;
}

inline v4 V4(real32 A, real32 B, real32 C, real32 D) {
	v4 Result = {};
	Result.X = A;
	Result.Y = B;
	Result.Z = C;
	Result.W = D;
	return Result;
}

//
// V2 Ops
//



inline v2 operator+(v2 A, v2 B) {
	v2 Result = { };
	Result.X = A.X + B.X;
	Result.Y = A.Y + B.Y;
	return Result;
}

inline v2 & operator+=(v2 &A, v2 B) {
	A = A + B;
	return A;
}

inline v2 operator-(v2 A) {
	v2 Result = { };
	Result.X = -A.X ;
	Result.Y = -A.Y ;
	return Result;
}

inline v2 operator-(v2 A, v2 B) {
	v2 Result = { };
	Result.X = A.X - B.X;
	Result.Y = A.Y - B.Y;
	return Result;
}

inline v2 operator*(real32 A, v2 B) {
	v2 Result = { };
	Result.X = A * B.X;
	Result.Y = A * B.Y;
	return Result;
}

inline v2 & operator*=(v2 &B, real32 A) {
	B = A * B;
	return B;
}

inline v2 operator*(v2 B, real32 A) {
	v2 Result = { };
	Result.X = A * B.X;
	Result.Y = A * B.Y;
	return Result;
}

inline v2 Hadamard(v2 A,v2 B) {
	v2 Result= {A.X * B.X, A.Y * B.Y};
	return Result;
}


inline real32 Inner(v2 A, v2 B) {
	real32 Result;
	Result = A.X * B.X + A.Y * B.Y;
	return Result;
}

//
// V3 Ops
//


inline v3 operator+(v3 A, v3 B) {
	v3 Result = { };
	Result.X = A.X + B.X;
	Result.Y = A.Y + B.Y;
	Result.Z = A.Z + B.Z;
	return Result;
}

inline v3 & operator+=(v3 &A, v3 B) {
	A = A + B;
	return A;
}

inline v3 operator-(v3 A) {
	v3 Result = { };
	Result.X = -A.X ;
	Result.Y = -A.Y ;
	Result.Z = -A.Z ;
	return Result;
}

inline v3 operator-(v3 A, v3 B) {
	v3 Result = { };
	Result.X = A.X - B.X;
	Result.Y = A.Y - B.Y;
	Result.Z = A.Z - B.Z;
	return Result;
}

inline v3 operator*(real32 A, v3 B) {
	v3 Result = { };
	Result.X = A * B.X;
	Result.Y = A * B.Y;
	Result.Z = A * B.Z;
	return Result;
}

inline v3 & operator*=(v3 &B, real32 A) {
	B = A * B;
	return B;
}

inline v3 operator*(v3 B, real32 A) {
	v3 Result = { };
	Result.X = A * B.X;
	Result.Y = A * B.Y;
	Result.Z = A * B.Z;
	return Result;
}

inline v3 Hadamard(v3 A,v3 B) {
	v3 Result= {A.X * B.X, A.Y * B.Y, A.Z * B.Z};
	return Result;
}


inline real32 Inner(v3 A, v3 B) {
	real32 Result;
	Result = A.X * B.X + A.Y * B.Y + A.Z * B.Z;
	return Result;
}
//
// V4 Ops
//

inline v4 operator+(v4 A, v4 B) {
	v4 Result = { };
	Result.X = A.X + B.X;
	Result.Y = A.Y + B.Y;
	Result.Z = A.Z + B.Z;
	Result.W = A.W + B.W;
	return Result;
}

inline v4 & operator+=(v4 &A, v4 B) {
	A = A + B;
	return A;
}

inline v4 operator-(v4 A) {
	v4 Result = { };
	Result.X = -A.X ;
	Result.Y = -A.Y ;
	Result.Z = -A.Z ;
	Result.W = -A.W ;
	return Result;
}

inline v4 operator-(v4 A, v4 B) {
	v4 Result = { };
	Result.X = A.X - B.X;
	Result.Y = A.Y - B.Y;
	Result.Z = A.Z - B.Z;
	Result.W = A.W - B.W;
	return Result;
}

inline v4 operator*(real32 A, v4 B) {
	v4 Result = { };
	Result.X = A * B.X;
	Result.Y = A * B.Y;
	Result.Z = A * B.Z;
	Result.W = A * B.W;
	return Result;
}

inline v4 & operator*=(v4 &B, real32 A) {
	B = A * B;
	return B;
}

inline v4 operator*(v4 B, real32 A) {
	v4 Result = { };
	Result.X = A * B.X;
	Result.Y = A * B.Y;
	Result.Z = A * B.Z;
	Result.W = A * B.W;
	return Result;
}


inline v4 Hadamard(v4 A,v4 B) {
	v4 Result= {A.X * B.X, A.Y * B.Y, A.Z * B.Z, A.W * B.W};
	return Result;
}


inline real32 Inner(v4 A, v4 B) {
	real32 Result;
	Result = A.X * B.X + A.Y * B.Y + A.Z * B.Z + A.W + B.W;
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

//get the length of a vector
inline real32 LengthSq(v2 A) {
	real32 Result = Inner(A, A);
	return Result;
}

//get the length of a vector
inline real32 LengthSq(v3 A) {
	real32 Result = Inner(A, A);
	return Result;
}


inline real32 Length(v2 A) {
	real32 Result = SquareRoot(LengthSq(A));
	return Result;
}

inline real32 Length(v3 A) {
	real32 Result = SquareRoot(LengthSq(A));
	return Result;
}


inline v3 Clamp01(v3 Value) {
	v3 Result;
	Result.X = Clamp(0.0f,Value.X,1.0f);
	Result.Y = Clamp(0.0f,Value.Y,1.0f);
	Result.Z = Clamp(0.0f,Value.Z,1.0f);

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

inline bool32 IsInRectangle(rectangle2 Rect,v2 Test) {
	bool32 Result = ((Test.X >= Rect.Min.X) &&
					(Test.X < Rect.Max.X) &&
					(Test.Y >= Rect.Min.Y)&&
					(Test.Y < Rect.Max.Y));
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
	bool32 Result = ((Test.X >= Rect.Min.X) &&
					(Test.X < Rect.Max.X) &&
					(Test.Y >= Rect.Min.Y)&&
					(Test.Y < Rect.Max.Y) &&
					(Test.Z >= Rect.Min.Z)&&
					(Test.Z < Rect.Max.Z));
	return Result;
}


inline bool32 RectanglesIntersect(rectangle3 A, rectangle3 B) {
	bool32 Result = !((B.Max.X < A.Min.X) ||
					(B.Min.X > A.Max.X) ||
					(B.Max.Y < A.Min.Y) ||
					(B.Min.Y > A.Max.Y) ||
					(B.Max.Z < A.Min.Z) ||
					(B.Min.Z > A.Max.Z) ); //Operator overloading < and > ?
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
inline v3
GetBarycentric(rectangle3 Rect, v3 P) {
	v3 Result ;
	Result.X = SafeRatio0((P.X - Rect.Min.X) , (Rect.Max.X - Rect.Min.X) );
	Result.Y = SafeRatio0((P.Y - Rect.Min.Y) , (Rect.Max.Y - Rect.Min.Y) );
	Result.Z = SafeRatio0((P.Z - Rect.Min.Z) , (Rect.Max.Z - Rect.Min.Z) );
	return Result;
}



#endif /* GAMEWORLD_MATH_H_ */
