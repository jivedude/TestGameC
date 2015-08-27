/*
 * GameWorld_math.h
 *
 *  Created on: Aug 22, 2015
 *      Author: jvanbro
 */

#ifndef GAMEWORLD_MATH_H_
#define GAMEWORLD_MATH_H_


struct v2 {
	real32 X,Y;
};


inline v2 operator+ (v2 A, v2 B) {
	v2 Result = {};
	Result.X = A.X + B.X;
	Result.Y = A.Y + B.Y;
	return Result;
}


inline v2  & operator+= (v2 &A, v2 B) {
	A = A + B;
	return A;
}

inline v2 operator- (v2 A, v2 B) {
	v2 Result = {};
	Result.X = A.X - B.X;
	Result.Y = A.Y - B.Y;
	return Result;
}


inline v2 operator* (real32 A, v2 B) {
	v2 Result = {};
	Result.X = A * B.X;
	Result.Y = A * B.Y;
	return Result;
}

inline v2 & operator*=(v2 &B,real32 A) {
	B = A * B;
	return B;
}

inline v2 operator* (v2 B, real32 A) {
	v2 Result = {};
	Result.X = A * B.X;
	Result.Y = A * B.Y;
	return Result;
}

inline real32 Inner(v2 A, v2 B) {
	real32 Result;
	Result = A.X * B.X + A.Y * B.Y;
	return Result;
}


inline real32 Square(real32 A) {
	real32 Result;
	Result = A * A;
	return Result;
}

//get the length of a vector
inline real32 LengthSq(v2 A) {
	real32 Result = Inner(A,A);
	return Result;
}

#endif /* GAMEWORLD_MATH_H_ */
