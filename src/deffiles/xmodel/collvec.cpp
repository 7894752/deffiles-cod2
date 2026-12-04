/*
===========================================================================
Call of Duty 2 converter plugins (2005) - source reconstruction.

===========================================================================
*/

// Texture vectors of a collision triangle (common/collvec.cpp).

#include <windows.h>
#include "assertive.h"
#include "../universal/q_shared.h"

#line 16
/*
=============
PlaneVector
=============
*/
static void PlaneVector( const float *n, const float *e, const float *p0, const float *p, const float *q, float *out ) {
	double c[3], d, scale, inv;

	c[0] = e[2] * n[1] - n[2] * e[1];
	c[1] = n[2] * e[0] - n[0] * e[2];
	c[2] = n[0] * e[1] - e[0] * n[1];
	d = ( ( p0[2] + q[2] ) * c[2] + ( p0[1] + q[1] ) * c[1] + ( p0[0] + q[0] ) * c[0] ) * 0.5;
	scale = p[2] * c[2] + p[1] * c[1] + p[0] * c[0] - d;
#line 16
	assertMsg( scale > 0, va( "scale = %lg", scale ) );
	inv = 1.0 / scale;
	out[0] = c[0] * inv;
	out[1] = c[1] * inv;
	out[2] = c[2] * inv;
	out[3] = d * inv;
}

/*
=============
CollVectors
=============
*/
void CollVectors( const float *p0, const float *p1, const float *p2, float *plane, float *svec, float *tvec ) {
	float e1[3], e2[3];

	e1[0] = p1[0] - p0[0];
	e1[1] = p1[1] - p0[1];
	e1[2] = p1[2] - p0[2];
	e2[0] = p2[0] - p0[0];
	e2[1] = p2[1] - p0[1];
	e2[2] = p2[2] - p0[2];
	PlaneVector( plane, e2, p0, p1, p2, svec );
	PlaneVector( e1, plane, p0, p2, p1, tvec );
}
