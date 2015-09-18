/*
 * GameWorld_random.h
 *
 *  Created on: Sep 14, 2015
 *      Author: jvanbro
 */

#ifndef GAMEWORLD_RANDOM_H_
#define GAMEWORLD_RANDOM_H_

#include <stdlib.h>

#define MAX_RANDOM_NUMBER 10000

static const real32 DIVISOR  = (1.0f / (real32) RAND_MAX);

struct random_series {
	uint32 RandomNumber[MAX_RANDOM_NUMBER];
	uint32 RandomNumberIndex;
};

inline random_series Seed(uint32 SeedValue) {
	random_series Series;
	srand(SeedValue);
	for(uint32 Index = 0 ; Index < MAX_RANDOM_NUMBER; Index ++) {
		Series.RandomNumber[Index] = rand();
	}
	Series.RandomNumberIndex = 0;
	return Series;
}

inline uint32 NextRandUint32(random_series *Series) {
	uint32 Result = Series->RandomNumber[Series->RandomNumberIndex++];
	if (Series->RandomNumberIndex >= MAX_RANDOM_NUMBER) {
		Series->RandomNumberIndex = 0;
	}
	return Result;
}

inline uint32 RandomChoice(random_series *Series, uint32 ChoiceCount) {
	uint32 Result = NextRandUint32(Series) % ChoiceCount;
	return Result;
}

inline real32 RandomUnilateral(random_series *Series) {
	real32 Result = DIVISOR * ((real32)NextRandUint32(Series) ) ;
	return Result;
}

inline real32 RandomBilateral(random_series *Series) {
	//returns between -1 and 1
	real32 Result = ((DIVISOR * (real32)NextRandUint32(Series)  * 2.0f) - 1 );
	return Result;
}

inline real32 RandomBetween(random_series *Series, real32 Min, real32 Max) {
	//real32 Range = Max - Min;
	//real32 Result = Min + RandomUnilateral(Series) * Range;
	real32 Result = Lerp(Min ,RandomUnilateral(Series) ,Max);
	return Result;

}

#endif /* GAMEWORLD_RANDOM_H_ */
