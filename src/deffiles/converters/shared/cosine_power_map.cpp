// The converter cosine lookup texture. The original object filename is unknown.
#include <windows.h>
#include <math.h>
#include "utils.h"
#include "q_round.h"

#define M_PI 3.14159265358979323846f

/*
==================
BuildCosinePowerMap

Fills a 32 x 256 table: column x is a glossiness level, row y the cosine raised to that level's specular power.
==================
*/
void BuildCosinePowerMap( float minGlossiness, byte *pic ) {
	double power;
	double glossiness;
	float value;
	int x, y;

	for ( x = 0; x < 32; x++ ) {
		if ( x == 31 ) {
			power = 30.0;
		} else {
			glossiness = x * ( 1.0f / 30.0f ) + minGlossiness;
			glossiness = min( 1.0, max( 0.0, glossiness ) );
			power = log( 0.1f ) / log( cos( ( 180.0 - glossiness * 175.0 ) * ( M_PI / 720.0 ) ) );
		}
		for ( y = 0; y < 256; y++ ) {
			value = (float)( pow( (double)( y * ( 1.0f / 255.0f ) ), power ) * 255.0 );
			pic[y * 32 + x] = RoundToInt( value );
		}
	}
}
