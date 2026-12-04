/*
===========================================================================
Call of Duty 2 converter plugins (2005) - source reconstruction.

Reconstructed to compile to the original binary.
===========================================================================
*/

// q_round.h -- biased x87 float to int rounding (same helper as the CoD1/UO q3map and the CoD5 cod2rad sources).
// fistp rounds with the current mode (round to nearest even); the 2^-30 bias breaks exact .5 ties upwards.

#ifndef Q_ROUND_H
#define Q_ROUND_H

/*
=============
RoundToInt
=============
*/
__inline int RoundToInt( float value ) {
	double bias = 9.31322574615478515625e-10;
	int i;
	__asm {
		fld value
		fadd bias
		fistp i
	}
	return i;
}

#endif
