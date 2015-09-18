/*
 * GameWorld.h
 *
 *  Created on: Jul 30, 2015
 *      Author: jvanbro
 */


#ifndef GAMEWORLD_INTRINSICS_H_
#define GAMEWORLD_INTRINSICS_H_

#include <math.h>

inline int32 RoundReal32ToInt32(real32 Real) {
	int32 Result = roundf(Real);
	return Result;
}

inline int32 FloorReal32ToInt32(real32 Real) {
	int32 Result = ceilf(Real);
	return Result;
}

inline int32 CeilReal32ToInt32(real32 Real) {
	int32 Result = ceilf(Real);
	return Result;
}

inline real32 SquareRoot(real32 Value) {
	real32 Result = sqrtf(Value);
	return Result;
}

inline real32 Sin(real32 Value) {
	real32 Result = sinf(Value);
	return Result;
}

inline real32 Cos(real32 Value) {
	real32 Result = cosf(Value);
	return Result;
}

inline real32 AbsoluteValue(real32 Value) {
	real32 Result = fabs(Value);
	return Result;
}


#endif /* GAMEWORLD_INTRINSICS_H_ */
