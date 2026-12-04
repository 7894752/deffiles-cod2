/*
===========================================================================
Call of Duty 2 converter plugins (2005) - source reconstruction.

===========================================================================
*/

/* xanim public interface (src/xanim/xanim_public.h): the DObj animation matrix and its inline helpers. */

#ifndef XANIM_PUBLIC_H
#define XANIM_PUBLIC_H

typedef struct DObjAnimMat_s {
	float quat[4];
	float trans[3];
	float transWeight;
} DObjAnimMat;

#define assertVec3NotNaN( v ) assert( !IS_NAN((v)[0]) && !IS_NAN((v)[1]) && !IS_NAN((v)[2]) )

__inline void LocalConvertQuatToMat( const DObjAnimMat *mat, vec3_t axis[3] ) {
	vec3_t scaledQuat;
	float xx, xy, xz, xw;
	float yy, yz, yw;
	float zz, zw;

	Vec3Scale( mat->quat, mat->transWeight, scaledQuat );
	xx = scaledQuat[0] * mat->quat[0];
	xy = scaledQuat[0] * mat->quat[1];
	xz = scaledQuat[0] * mat->quat[2];
	xw = scaledQuat[0] * mat->quat[3];
	yy = scaledQuat[1] * mat->quat[1];
	yz = scaledQuat[1] * mat->quat[2];
	yw = scaledQuat[1] * mat->quat[3];
	zz = scaledQuat[2] * mat->quat[2];
	zw = scaledQuat[2] * mat->quat[3];
	axis[0][0] = 1.0f - ( yy + zz );
	axis[0][1] = xy + zw;
	axis[0][2] = xz - yw;
	axis[1][0] = xy - zw;
	axis[1][1] = 1.0f - ( xx + zz );
	axis[1][2] = yz + xw;
	axis[2][0] = xz + yw;
	axis[2][1] = yz - xw;
	axis[2][2] = 1.0f - ( xx + yy );
	assertVec3NotNaN( axis[0] );
	assertVec3NotNaN( axis[1] );
	assertVec3NotNaN( axis[2] );
}

/*
=============
LocalMatrixTransformVectorQuatTrans
=============
*/
__inline void LocalMatrixTransformVectorQuatTrans( const vec3_t in, const DObjAnimMat *mat, vec3_t out ) {
	vec3_t axis[3];

	LocalConvertQuatToMat( mat, axis );
	out[0] = in[0] * axis[0][0] + in[1] * axis[1][0] + in[2] * axis[2][0] + mat->trans[0];
	out[1] = in[0] * axis[0][1] + in[1] * axis[1][1] + in[2] * axis[2][1] + mat->trans[1];
	out[2] = in[0] * axis[0][2] + in[1] * axis[1][2] + in[2] * axis[2][2] + mat->trans[2];
}

#endif
