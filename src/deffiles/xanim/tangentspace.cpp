/*
===========================================================================
Call of Duty 2 converter plugins (2005) - source reconstruction.

===========================================================================
*/

/* Tangent space generation for the model converter (universal/tangentspace.cpp). */

#include <windows.h>
#include <math.h>
#include "assertive.h"
#include "../universal/com_math.h"
#include "../universal/com_vector.h"

#line 18
#include "../shared/tangentspace.h"

/*
=============
TriangleTangents
=============
*/
void TriangleTangents( const float *xyz0, const float *xyz1, const float *xyz2,
	const float *st0, const float *st1, const float *st2, vec3_t tangent, vec3_t binormal ) {
	float	ds1, dt1, ds2, dt2, edge1, edge2;
	int		k;
	ds1 = st1[0] - st0[0];
	ds2 = st2[0] - st0[0];
	dt1 = st1[1] - st0[1];
	dt2 = st2[1] - st0[1];
	if ( ds1 * dt2 < ds2 * dt1 ) {
		for ( k = 0; k < 3; k++ ) {
			edge1 = xyz1[k] - xyz0[k];
			edge2 = xyz2[k] - xyz0[k];
			tangent[k] = edge2 * dt1 - edge1 * dt2;
			binormal[k] = edge1 * ds2 - edge2 * ds1;
		}
	} else {
		for ( k = 0; k < 3; k++ ) {
			edge1 = xyz1[k] - xyz0[k];
			edge2 = xyz2[k] - xyz0[k];
			tangent[k] = edge1 * dt2 - edge2 * dt1;
			binormal[k] = edge2 * ds1 - edge1 * ds2;
		}
	}
	Vec3Normalize( tangent );
	Vec3Normalize( binormal );
}

/*
=============
AngleBetweenNormals
=============
*/
static float AngleBetweenNormals( const vec3_t a, const vec3_t b ) {
	float	cosine;
	cosine = DotProduct( a, b );
	if ( cosine <= -1.0f ) {
		return -3.14159265f;
	}
	if ( cosine >= 1.0f ) {
		return 3.14159265f;
	}
	return acos( cosine );
}

// The angle of the triangle at each of its corners, used as the weight of that corner.
/*
=============
CornerAngles
=============
*/
static void CornerAngles( const TangentSpaceSources *sources, int i0, int i1, int i2, vec3_t angles ) {
	vec3_t	edge20, edge12, edge01;
	const float	*xyz0, *xyz1, *xyz2;
	xyz0 = (float *)( (char *)sources->xyz + sources->xyzStride * i0 );
	xyz1 = (float *)( (char *)sources->xyz + sources->xyzStride * i1 );
	xyz2 = (float *)( (char *)sources->xyz + sources->xyzStride * i2 );
	Vec3Sub( xyz0, xyz1, edge01 );
	Vec3Sub( xyz1, xyz2, edge12 );
	Vec3Sub( xyz2, xyz0, edge20 );
	Vec3Normalize( edge01 );
	Vec3Normalize( edge12 );
	Vec3Normalize( edge20 );
	angles[0] = AngleBetweenNormals( edge20, edge01 );
	angles[1] = AngleBetweenNormals( edge01, edge12 );
	angles[2] = AngleBetweenNormals( edge12, edge20 );
}

// Dead-code reconstruction (not original source). The map converter supplies three position/UV pairs and two output directions to TriangleTangents.

/*
=============
TangentSpace_CalcTriangleTangents
=============
*/
static void TangentSpace_CalcTriangleTangents( const TangentSpaceSources *sources, int i0, int i1, int i2, vec3_t tangent,
	vec3_t binormal ) {
	TriangleTangents( (float *)( (char *)sources->xyz + sources->xyzStride * i0 ), (float *)( (char *)sources->xyz + sources->xyzStride * i1 ),
		(float *)( (char *)sources->xyz + sources->xyzStride * i2 ), (float *)( (char *)sources->st + sources->stStride * i0 ),
		(float *)( (char *)sources->st + sources->stStride * i1 ), (float *)( (char *)sources->st + sources->stStride * i2 ),
		tangent, binormal );
}

// Dead-code reconstruction (not original source). The map converter accumulates the scaled direction into a strided vertex stream.

/*
=============
TangentSpace_AddWeighted
=============
*/
static void TangentSpace_AddWeighted( const vec3_t dir, float weight, float *base, int stride, int index ) {
	float *v;

	v = (float *)( (char *)base + stride * index );
	Vec3Mad( v, weight, dir, v );
}

/*
=============
CalculateTangentSpace
=============

Dead-code reconstruction (not original source). The June constant pool contains the double zero used in the handedness test. The map converter supplies the strided tangent accumulators.
*/
#line 153
void CalculateTangentSpace( const TangentSpaceSources *sources, int vertCount, const unsigned short *indices,
	int indexCount ) {
	vec3_t	triTangent, triBinormal, angles;
	float	*tangent, *binormal;
	const float	*normal;
	float	d;
	int		i, i0, i1, i2;

	assert( sources );
	assert( indices );
	assert( vertCount <= MAX_TANGENT_SPACE_VERTS );

	for ( i = 0; i < vertCount; i++ ) {
		Vec3Clear( (float *)( (char *)sources->tangent + sources->tangentStride * i ) );
		Vec3Clear( (float *)( (char *)sources->binormal + sources->binormalStride * i ) );
	}

	for ( i = 0; i < indexCount; i += 3 ) {
		i0 = indices[i];
		i1 = indices[i + 1];
		i2 = indices[i + 2];
#line 180
		assert( i0 >= 0 && i0 < vertCount );
		assert( i1 >= 0 && i1 < vertCount );
		assert( i2 >= 0 && i2 < vertCount );

		TangentSpace_CalcTriangleTangents( sources, i0, i1, i2, triTangent, triBinormal );

		CornerAngles( sources, i0, i1, i2, angles );

		TangentSpace_AddWeighted( triTangent, angles[0], sources->tangent, sources->tangentStride, i0 );
		TangentSpace_AddWeighted( triTangent, angles[1], sources->tangent, sources->tangentStride, i1 );
		TangentSpace_AddWeighted( triTangent, angles[2], sources->tangent, sources->tangentStride, i2 );
		TangentSpace_AddWeighted( triBinormal, angles[0], sources->binormal, sources->binormalStride, i0 );
		TangentSpace_AddWeighted( triBinormal, angles[1], sources->binormal, sources->binormalStride, i1 );
		TangentSpace_AddWeighted( triBinormal, angles[2], sources->binormal, sources->binormalStride, i2 );

	}

	tangent = sources->tangent;
	binormal = sources->binormal;
	normal = sources->normal;
	for ( i = 0; i < vertCount; i++ ) {
		// make the tangent perpendicular to the normal
		d = -Vec3Dot( normal, tangent );
		Vec3Mad( tangent, d, normal, tangent );
		if ( Vec3Normalize( tangent ) < 0.001f ) {
			Vec3Cross( binormal, normal, tangent );
			if ( Vec3Normalize( tangent ) < 0.001f ) {
				PerpendicularVector( normal, tangent );
			}
		}

		// the binormal completes the frame, keeping the side of the accumulated one
		Vec3Cross( normal, tangent, triBinormal );
		if ( Vec3Dot( triBinormal, binormal ) < 0.0 ) {
			Vec3Negate( triBinormal, binormal );
		} else {
			Vec3Copy( triBinormal, binormal );
		}
		tangent = (float *)( (char *)tangent + sources->tangentStride );
		binormal = (float *)( (char *)binormal + sources->binormalStride );
		normal = (const float *)( (const char *)normal + sources->normalStride );
	}
}
