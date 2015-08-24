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




#endif /* GAMEWORLD_INTRINSICS_H_ */
