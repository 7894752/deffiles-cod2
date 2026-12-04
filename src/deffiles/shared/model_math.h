/* Plane layout, normal table size and floating-point constants for model geometry. */

#ifndef CONVERTER_MODEL_MATH_H
#define CONVERTER_MODEL_MATH_H

typedef struct cplane_s {
	vec3_t normal;
	float dist;
	byte type;
	byte signbits;
	byte pad[2];
} cplane_t;

#define IS_NAN( x ) ( ( *(int *)&(x) & 0x7f800000 ) == 0x7f800000 )
#define NUMVERTEXNORMALS 162

#ifndef M_PI
#define M_PI 3.14159265358979323846f
#endif
#undef DEG2RAD
#undef RAD2DEG
#define DEG2RAD( a ) ( (a) * (M_PI / 180.0f) )
#define RAD2DEG( a ) ( ( (a) * 180.0f ) / M_PI )

#endif
