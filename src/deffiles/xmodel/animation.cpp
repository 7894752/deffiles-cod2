/*
===========================================================================
Call of Duty 2 converter plugins (2005) - source reconstruction.

===========================================================================
*/

// xmodel converter: model/surface/skin output.

#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <math.h>
#include <malloc.h>
#include <limits.h>
#include <float.h>
#include "convert_value.h"
#include "skelmodel.h"
#include "assertive.h"
#include "../universal/com_math.h"
#include "../shared/model_byteorder.h"
#include "../universal/com_vector.h"

#define LittleFloatWrite LittleFloatWrite_Util

#line 31
extern CollModel collmodel;

/*
=============
SkelModel::WriteColor
=============
*/
void SkelModel::WriteColor( const unsigned char *color ) {
	unsigned char out[4];

	if ( platform == PLATFORM_XENON ) {
		out[1] = color[0];
		out[2] = color[1];
		out[3] = color[2];
		out[0] = color[3];
	} else {
#line 40
		sanityCheck( platform == PLATFORM_PC );
		out[2] = color[0];
		out[1] = color[1];
		out[0] = color[2];
		out[3] = color[3];
	}
	SafeWrite( file, out, sizeof( out ) );
}

/*
=============
MatrixToQuat
=============
*/
void MatrixToQuat( float axis[3][3], float quat[4] ) {
	AxisToQuat( axis, quat );
	if ( quat[3] < 0 ) {
		quat[0] *= -1;
		quat[1] *= -1;
		quat[2] *= -1;
		quat[3] *= -1;
	}
}

/*
=============
QuatToShort
=============
*/
static void QuatToShort( float *quat, short *iQuat ) {
	float q[4];
	float S;
	int iQ[4];
	int w, k;

	Vec4Copy( quat, q );  // Dead-code reconstruction (not original source). The mapped four-component helper copies the input quaternion before packing.
	if ( q[3] < 0 ) {
		q[0] = -q[0];
		q[1] = -q[1];
		q[2] = -q[2];
		q[3] = -q[3];
	}
	S = q[0] * q[0] + q[1] * q[1] + q[2] * q[2] + q[3] * q[3];
#line 75
	assert( S );
	S = 32767.0f / sqrt( S );

	for ( k = 0; k < 3; k++ ) {
		iQ[k] = (int)floor( S * q[k] + 0.5f );

#line 81
		assert( iQ[k] == (short) iQ[k] );
		iQuat[k] = (short) iQ[k];
	}

	w = 32767 * 32767 - iQ[0] * iQ[0] - iQ[1] * iQ[1] - iQ[2] * iQ[2];
	if ( w > 0 ) iQ[3] = (int)floor( sqrt( (float)w ) + 0.5f );
	else iQ[3] = 0;

#line 89
	assert( iQ[3] == (short) iQ[3] );
	iQuat[3] = (short) iQ[3];
}

/*
=============
SkelModel::WriteQuat
=============
*/
void SkelModel::WriteQuat( const short *q ) {
	short s[3];
	int i;

	s[0] = q[0];
	s[1] = q[1];
	s[2] = q[2];
	if ( q[3] < 0 ) {
		s[0] = -s[0];
		s[1] = -s[1];
		s[2] = -s[2];
	}
	for ( i = 0; i < 3; i++ ) {
		s[i] = LittleShort( s[i] );
	}
	SafeWrite( file, s, sizeof( s ) );
}

/*
=============
SkelModel::WriteBlend
=============
*/
void SkelModel::WriteBlend( const Blend *blend, const vec3_t offset ) {
	short sBone;

#line 1058
	assert( blend->bone == (short) blend->bone );
	sBone = LittleShort( (short)blend->bone );
	SafeWrite( file, &sBone, 2 );
	WriteVec3( offset );
}

/*
=============
SkelModel::CopyFile
=============
*/
void SkelModel::CopyFile( const char *srcFilename, const char *destFilename ) {
	FILE *src, *dest;
	long size;
	char *buffer;
	LPVOID message;

	src = fopen( srcFilename, "rb" );
	if ( !src ) {
		FormatMessage( FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, NULL, GetLastError(), MAKELANGID( LANG_NEUTRAL, SUBLANG_DEFAULT ), (LPTSTR)&message, 0, NULL );
		fclose( file );
		Error( "could not open source file '%s', reason: '%s'", srcFilename, message );
		return;
	}
	fseek( src, 0, SEEK_END );
	size = ftell( src );
	fseek( src, 0, SEEK_SET );
	buffer = (char *)malloc( size );
	if ( fread( buffer, 1, size, src ) != size ) {
		fclose( file );
		Error( "Short read in SkelModel::CopyFile" );
		return;
	}
	fclose( src );

	dest = fopen( destFilename, "wb" );
	if ( !dest ) {
		FormatMessage( FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, NULL, GetLastError(), MAKELANGID( LANG_NEUTRAL, SUBLANG_DEFAULT ), (LPTSTR)&message, 0, NULL );
		free( buffer );
		fclose( file );
		Error( "could not open destination file '%s', reason: '%s'", destFilename, message );
		return;
	}
	if ( fwrite( buffer, 1, size, dest ) != size ) {
		fclose( file );
		Error( "Short write in SkelModel::CopyFile" );
		return;
	}
	fclose( dest );
	free( buffer );
}

/*
=============
SkelModel::ImageLanguage

Resolve the optional language component between the first and last dot.
=============
*/
const char *SkelModel::ImageLanguage( const char *filename, int *language ) {
	const char *languages[] = {
		"english", "french", "german", "italian", "spanish", "british", "russian", "polish",
		"korean", "taiwanese", "japanese", "chinese", "thai", "leet"
	};
	const char *first, *last;
	int i, length;

	*language = 0;
	last = strrchr( filename, '.' );
	first = strchr( filename, '.' );
	if ( !last || !first ) {
		return 0;
	}
	if ( last == first ) {
		return languages[0];
	}
	filename = first + 1;
	length = last - filename;
	if ( length < 1 ) {
		return languages[0];
	}
	for ( i = 0; i < 14; i++ ) {
		if ( strlen( languages[i] ) == length && !strnicmp( languages[i], filename, length ) ) {
			*language = i;
			return languages[i];
		}
	}
	return 0;
}

/*
=============
SkelModel::StripImageLanguage
=============
*/
char *SkelModel::StripImageLanguage( const char *filename ) {
	static char stripped[MAX_SKIN_LEN];
	const char *first, *last;

	last = strrchr( filename, '.' );
	first = strchr( filename, '.' );
	if ( !last || !first || last == first ) {
		strcpy( stripped, filename );
		return stripped;
	}
	strncpy( stripped, filename, first - filename );
	stripped[first - filename] = 0;
	strcat( stripped, last );
	return stripped;
}

/*
=============
SkelModel::QuantizeBlendWeights

Splits the weight of a vertex into a main byte weight and 16 bit minor weights that sum to 0x10000.
=============
*/
void SkelModel::QuantizeBlendWeights( float mainWeight, const float *minorWeights, int minorWeightCount, unsigned char *mainWeightByte, unsigned short *minorWeightShorts ) {
	int adjustedMinorWeights[MAX_VERT_BLENDS];
	int intWeight, totalWeight, remainder, minorWeightIndex, quotient;
	unsigned char byteWeight;

#line 1249
	assert( mainWeight >= 0 );
#line 1250
	assert( mainWeight <= 1.0f );
#line 1251
	assert( minorWeightCount > 0 );

	intWeight = (int)( mainWeight * 256.0f );
#line 1254
	assertWithInt( intWeight <= 0xFF && intWeight >= 0, intWeight );
	byteWeight = (unsigned char)intWeight;
	totalWeight = intWeight << 8;
#line 1258
	assertWithInt( totalWeight <= 0xFFFF && totalWeight >= 0, totalWeight );

	for ( minorWeightIndex = 0; minorWeightIndex < minorWeightCount; minorWeightIndex++ ) {
		adjustedMinorWeights[minorWeightIndex] = (int)( minorWeights[minorWeightIndex] * 65536.0f );
#line 1263
		assertWithInt( adjustedMinorWeights[minorWeightIndex] <= 0xFFFF && adjustedMinorWeights[minorWeightIndex] >= 0, adjustedMinorWeights[minorWeightIndex] );
		totalWeight += adjustedMinorWeights[minorWeightIndex];
	}

	remainder = 0x10000 - totalWeight;
	while ( remainder > 0xFF ) {
		if ( byteWeight == 0xFF ) {
			break;
		}
		remainder -= 0x100;
		byteWeight++;
	}
	while ( remainder < -0xFF ) {
		if ( byteWeight == 0 ) {
			break;
		}
		remainder += 0x100;
		byteWeight--;
	}
#line 1287
	assertWithInt( abs( remainder ) <= 0xFF && abs( remainder ) >= 0, remainder );

	quotient = 0;
	if ( remainder > 0 ) {
		if ( remainder >= minorWeightCount ) {
			quotient = remainder / minorWeightCount;
			remainder -= quotient * minorWeightCount;
		}
		for ( minorWeightIndex = 0; minorWeightIndex < minorWeightCount; minorWeightIndex++ ) {
			adjustedMinorWeights[minorWeightIndex] += quotient;
			if ( remainder ) {
				adjustedMinorWeights[minorWeightIndex]++;
				remainder--;
			}
		}
	} else if ( remainder < 0 ) {
		if ( -remainder >= minorWeightCount ) {
			quotient = remainder / minorWeightCount;
			remainder += quotient * minorWeightCount;
		}
		for ( minorWeightIndex = 0; minorWeightIndex < minorWeightCount; minorWeightIndex++ ) {
			adjustedMinorWeights[minorWeightIndex] -= quotient;
			if ( remainder < 0 ) {
				adjustedMinorWeights[minorWeightIndex]--;
				remainder++;
			}
		}
	}

	totalWeight = byteWeight * 256;
	for ( minorWeightIndex = 0; minorWeightIndex < minorWeightCount; minorWeightIndex++ ) {
		totalWeight += adjustedMinorWeights[minorWeightIndex];
	}
#line 1336
	assert( totalWeight == 0x10000 );

	*mainWeightByte = byteWeight;
	for ( minorWeightIndex = 0; minorWeightIndex < minorWeightCount; minorWeightIndex++ ) {
		minorWeightShorts[minorWeightIndex] = LittleShort( (short)adjustedMinorWeights[minorWeightIndex] );
	}
}


// Write the index list, vertex attributes and bone blends for one surface.
/*
=============
SkelModel::WriteSurface
=============
*/
void SkelModel::WriteSurface( ModelSurface *surf ) {
	unsigned short *triangleIndices[2];
	int *remap;
	int *invMap;
	int *uniqueVerts;
	char *imageName;
	unsigned short *indices;
	SurfVert *vert;
	Blend *blend;
	BonePose *pose;
	float mat[3][3];
	float weights[MAX_VERT_BLENDS];
	unsigned short minorWeights[MAX_VERT_BLENDS];
	vec3_t offset, local, check;
	int st[2];
	short sNumverts, sNumtris, sBoneIndex, sNumblends, sIndex;
	unsigned char tile, vertBlends, mainWeight;
	float weight;
	int numUniqueVerts, numblends;
	int i, j, k, vertIndex;

	imageName = model.materials[surf->material].name;
	if ( !surf->numtris ) {
		fclose( file );
		Error( "surface '%s' has no tris\n", imageName );
	}

	triangleIndices[0] = new unsigned short[surf->numtris * 3];
	triangleIndices[1] = new unsigned short[surf->numtris * 3];
	for ( j = 0, indices = triangleIndices[0]; j < surf->numtris; j++, indices += 3 ) {
		indices[0] = surf->tris[j].index[0];
		indices[1] = surf->tris[j].index[1];
		indices[2] = surf->tris[j].index[2];
#line 1398
		assert( indices[0] != indices[1] && indices[0] != indices[2] && indices[1] != indices[2] );
	}

	remap = new int[surf->numtris * 3];
	D3DXOptimizeFaces( triangleIndices[0], surf->numtris, surf->numverts, FALSE, (DWORD *)remap );
	for ( j = 0; j < surf->numtris; j++ ) {
		triangleIndices[1][remap[j] * 3] = triangleIndices[0][j * 3];
		triangleIndices[1][remap[j] * 3 + 1] = triangleIndices[0][j * 3 + 1];
		triangleIndices[1][remap[j] * 3 + 2] = triangleIndices[0][j * 3 + 2];
	}
	D3DXOptimizeVertices( triangleIndices[1], surf->numtris, surf->numverts, FALSE, (DWORD *)remap );

	invMap = new int[surf->numverts];
	for ( j = 0; j < surf->numverts; j++ ) {
		invMap[remap[j]] = j;
	}
	numUniqueVerts = 0;
	uniqueVerts = new int[surf->numverts];
	for ( j = 0; j < surf->numverts; j++ ) {
		vertIndex = surf->verts[invMap[j]].index;
		for ( i = 0; i < numUniqueVerts; i++ ) {
			if ( uniqueVerts[i] == vertIndex ) {
				break;
			}
		}
		if ( i == numUniqueVerts ) {
			uniqueVerts[numUniqueVerts++] = vertIndex;
		}
	}
	surf->numUniqueVerts = numUniqueVerts;

	tile = surf->state;
	SafeWrite( file, &tile, 1 );
#line 1439
	assert( surf->numverts == (short) surf->numverts );
	sNumverts = LittleShort( surf->numverts );
	SafeWrite( file, &sNumverts, 2 );
#line 1443
	assert( surf->numtris == (short) surf->numtris );
	sNumtris = LittleShort( surf->numtris );
	SafeWrite( file, &sNumtris, 2 );
#line 1447
	assert( surf->boneIndex == (short) surf->boneIndex );
	sBoneIndex = LittleShort( surf->boneIndex );
	SafeWrite( file, &sBoneIndex, 2 );

	if ( surf->boneIndex == -1 ) {
		numblends = 0;
		vert = surf->verts;
		for ( i = 0; i < surf->numverts; i++, vert++ ) {
#line 1458
			assert( model.verts[vert->index].numbones > 0 );
			numblends += model.verts[vert->index].numbones - 1;
		}
#line 1462
		assert( numblends == (short) numblends );
		sNumblends = LittleShort( numblends );
		SafeWrite( file, &sNumblends, 2 );
	}

	for ( i = 0; i < surf->numverts; i++ ) {
		vert = &surf->verts[invMap[i]];
		check[0] = Vec3Dot( vert->normal, vert->tangent );
		check[1] = Vec3Dot( vert->tangent, vert->binormal );
		check[2] = Vec3Dot( vert->binormal, vert->normal );
#line 1476
		assert( Vec3CompareEpsilon( check, vec3_origin ) );
		WriteVec3( vert->normal );
		WriteColor( vert->color );
		st[0] = LittleFloatWrite( vert->st[0] );
		st[1] = LittleFloatWrite( vert->st[1] );
		SafeWrite( file, st, sizeof( st ) );
		WriteVec3( vert->binormal );
		WriteVec3( vert->tangent );

		blend = model.verts[vert->index].blend;
		pose = &model.poses->pose[blend->bone];
		Vec3Sub( model.verts[vert->index].pos, pose->origin, offset );
		MatrixTranspose( pose->axis, mat );
		MatrixTransformVector( offset, mat, local );
#line 1497
		assert( surf->boneIndex == -1 || model.verts[vert->index].numbones == 1 );
		if ( surf->boneIndex == -1 ) {
#line 1500
			assert( model.verts[vert->index].numbones > 0 );
			assert( model.verts[vert->index].numbones == (short) model.verts[vert->index].numbones );
			vertBlends = model.verts[vert->index].numbones - 1;
			SafeWrite( file, &vertBlends, 1 );
#line 1505
			assert( model.verts[vert->index].numbones != 1 || model.verts[vert->index].blend[0].weight == 1.f );
			WriteBlend( blend, local );
			weight = blend->weight;
#line 1509
			assert( model.verts[vert->index].numbones > 0 );
			if ( model.verts[vert->index].numbones != 1 ) {
				for ( k = 1; k < model.verts[vert->index].numbones; k++ ) {
					weights[k - 1] = model.verts[vert->index].blend[k].weight;
				}
				QuantizeBlendWeights( weight, weights, model.verts[vert->index].numbones - 1, &mainWeight, minorWeights );
				SafeWrite( file, &mainWeight, 1 );
			}
			for ( k = 1; k < model.verts[vert->index].numbones; k++ ) {
				blend = &model.verts[vert->index].blend[k];
				pose = &model.poses->pose[blend->bone];
				Vec3Sub( model.verts[vert->index].pos, pose->origin, offset );
				MatrixTranspose( pose->axis, mat );
				MatrixTransformVector( offset, mat, local );
				WriteBlend( blend, local );
				SafeWrite( file, &minorWeights[k - 1], 2 );
			}
		} else {
			WriteVec3( local );
		}
	}

	for ( i = 0; i < surf->numtris * 3; i++ ) {
		sIndex = LittleShort( (short)remap[triangleIndices[1][i]] );
		SafeWrite( file, &sIndex, 2 );
	}
	delete[] uniqueVerts;
	delete[] invMap;
	delete[] remap;
	delete[] triangleIndices[0];
	delete[] triangleIndices[1];
}
// Write the hierarchy and local base pose, followed by the bone names and classifications.
/*
=============
SkelModel::WriteParts
=============
*/
void SkelModel::WriteParts( const char *filename ) {
	ModelBone *boneName;
	BonePose *parentPose, *pose;
	float parentAxis[4][3], localAxis[3][3];
	vec3_t pos, offset;
	float quat[4];
	short iQuat[4];
	short version, numBones;
	unsigned char iParent;
	unsigned char classification;
	short numRootBones;
	short numChildBones;
	int parentIndex;
	int i, j;

#line 1576
	assert( model.numframes );
	file = SafeOpenWrite( filename );
	version = LittleShort( XMODEL_VERSION );
	SafeWrite( file, &version, 2 );
	numRootBones = 0;
	for ( i = 0; i < model.numbones; i++ ) {
		if ( model.bones[i].parent != -1 ) {
			break;
		}
		numRootBones++;
	}
#line 1592
	assert( model.numbones == (short) model.numbones );
	numChildBones = model.numbones - numRootBones;
	numBones = LittleShort( numChildBones );
	SafeWrite( file, &numBones, 2 );
	numBones = LittleShort( numRootBones );
	SafeWrite( file, &numBones, 2 );
	for ( j = numRootBones; j < model.numbones; j++ ) {
		parentIndex = model.bones[j].parent;
#line 1606
		assert( parentIndex >= 0 );
#line 1607
		assert( parentIndex < j );
#line 1608
		assert( parentIndex == (unsigned char) parentIndex );
		iParent = (unsigned char)parentIndex;
		SafeWrite( file, &iParent, 1 );
		parentPose = &model.poses->pose[parentIndex];
		pose = &model.poses->pose[j];
		MatrixTranspose( parentPose->axis, parentAxis );
		pos[0] = parentPose->origin[0] * -1;
		pos[1] = parentPose->origin[1] * -1;
		pos[2] = parentPose->origin[2] * -1;
		MatrixTransformVector( pos, parentAxis, parentAxis[3] );
		MatrixMultiply( pose->axis, parentAxis, localAxis );
		if ( writeOffsets ) {
			MatrixTransformVector43( pose->origin, parentAxis, offset );
		} else {
			offset[0] = 0;
			offset[1] = 0;
			offset[2] = 0;
		}
		WriteVec3( offset );
		AxisToQuat( localAxis, quat );
		if ( quat[3] < 0 ) {
			quat[0] *= -1;
			quat[1] *= -1;
			quat[2] *= -1;
			quat[3] *= -1;
		}
		QuatToShort( quat, iQuat );
		WriteQuat( iQuat );
	}
	for ( i = 0; i < model.numbones; i++ ) {
		boneName = &model.bones[i];
		SafeWrite( file, boneName->name, strlen( boneName->name ) + 1 );
	}
	for ( i = 0; i < model.numbones; i++ ) {
		boneName = &model.bones[i];
		classification = boneName->classification;
#line 1648
		assert( boneName->classification == classification );
		SafeWrite( file, &classification, 1 );
	}
	fclose( file );
}

// Resolve material overrides and collect the skin names of the surfaces.
/*
=============
SkelModel::ApplySkinOverrides
=============
*/
void SkelModel::ApplySkinOverrides( SurfaceNames *surfNames, SkinOverride *overrides, int numOverrides ) {
	int *overrideTable;
	ModelSurface *surf;
	MaterialName *image;
	const char *skinName;
	int imageIndex;
	int i, k, o, index;

	overrideTable = (int *)alloca( model.numMaterials * sizeof( int ) );
	for ( i = 0; i < model.numMaterials; i++ ) {
		overrideTable[i] = -1;
	}
	for ( k = 0; k < numOverrides; k++ ) {
		image = FindImage( overrides[k].material );
		if ( !image ) {
			continue;
		}
		imageIndex = image - model.materials;
		o = overrideTable[imageIndex];
		if ( o >= 0 ) {
			Error( "skinOverride '%s' cannot be applied due to conflict with previous override '%s'", overrides[k].skin, overrides[o].skin );
		}
		overrideTable[imageIndex] = k;
	}
#line 1687
	assert( model.numsurfaces < MAX_SURFACES );
	surfNames->num = 0;
	surf = model.surfaces;
	for ( i = 0; i < model.numsurfaces; i++, surf++ ) {
		skinName = model.materials[surf->material].name;
		if ( stricmp( skinName, "blank.jpg" ) ) {
			index = surf->material;
			if ( overrideTable[index] >= 0 ) {
				skinName = overrides[overrideTable[index]].skin;
				overrides[overrideTable[index]].used = true;
			}
		}
		surfNames->names[i] = (char *)malloc( strlen( skinName ) + 1 );
		strcpy( surfNames->names[i], skinName );
#line 1705
		assert( i == surfNames->num );
		surfNames->num++;
	}
}

// Write the surface geometry file.
/*
=============
SkelModel::WriteSurfaces
=============
*/
void SkelModel::WriteSurfaces( const char *filename ) {
	ModelSurface *surf;
	short version, numsurfaces;
	int numtris;
	int numPhysiqued, numPhysiquedVerts, numPhysiquedUniqueVerts;
	int i;

	if ( !model.numsurfaces ) {
		Error( "xmodel '%s' has no surfaces", filename );
	}
	numtris = 0;
	surf = model.surfaces;
	for ( i = 0; i < model.numsurfaces; i++, surf++ ) {
		numtris += surf->numtris;
	}
#line 1734
	assertMsg( model.numfaces == numtris + model.unusedFaces, va( "%i != %i + %i", model.numfaces, numtris, model.unusedFaces ) );
	file = SafeOpenWrite( filename );
	version = LittleShort( XMODEL_VERSION );
	SafeWrite( file, &version, 2 );
#line 1741
	assert( model.numsurfaces == (short) model.numsurfaces );
	numsurfaces = LittleShort( model.numsurfaces );
	SafeWrite( file, &numsurfaces, 2 );
	surf = model.surfaces;
	for ( i = 0; i < model.numsurfaces; i++, surf++ ) {
		if ( surf->numtris * 3 > surf->numverts * TRI_VERT_RATIO ) {
			exceedsTriVertRatio = true;
		}
		if ( surf->boneIndex == -1 ) {
			hasPhysiquedSurface = true;
		}
		WriteSurface( surf );
	}
#line 1757
	assert( model.unusedFaces >= 0 );
	if ( model.unusedFaces ) {
		printf( "*** %d degenerate tris discarded ***\n", model.unusedFaces );
	}
	printf( "\nSurface summary:\n" );
	surf = model.surfaces;
	for ( i = 0; i < model.numsurfaces; i++, surf++ ) {
		printf( "%s (%d tris, %d verts, %d unique verts%s)\n", model.materials[surf->material].name, surf->numtris,
			surf->numverts, surf->numUniqueVerts, surf->boneIndex == -1 ? ", physiqued" : "" );
	}
	surf = model.surfaces;
	for ( i = 0; i < model.numsurfaces; i++, surf++ ) {
		if ( surf->boneIndex == -1 ) {
			numPhysiqued = 0;
			numPhysiquedVerts = 0;
			numPhysiquedUniqueVerts = 0;
			printf( "\nphysiqued verts:\n" );
			surf = model.surfaces;
			for ( i = 0; i < model.numsurfaces; i++, surf++ ) {
				if ( surf->boneIndex == -1 ) {
					numPhysiqued += surf->numtris;
					numPhysiquedVerts += surf->numverts;
					numPhysiquedUniqueVerts += surf->numUniqueVerts;
				}
			}
			printf( "%d tris, %d verts, %d unique verts\n", numPhysiqued, numPhysiquedVerts, numPhysiquedUniqueVerts );
			break;
		}
	}
	fclose( file );
}

// Write the model file: LOD list, bounds, collision surfaces, skin names and bone bounds.
/*
=============
SkelModel::WriteXModel
=============
*/
void SkelModel::WriteXModel( const char *filename, ModelLods *lods, SurfaceNames *surfNames ) {
	FILE *file;
	CollSurface *collSurf;
	CollTri *tri;
	ModelBone *bone;
	int v[4];
	int v3[3];
	int value;
	int dist;
	int collisionLod;
	int iValue;
	unsigned char flags;
	short sNumsurfaces;
	short version;
	int i, j;

	file = SafeOpenWrite( filename );
	version = LittleShort( XMODEL_VERSION );
	SafeWrite( file, &version, 2 );
	flags = lods->flags;
	SafeWrite( file, &flags, 1 );
	value = LittleFloatWrite( lods->mins[0] );
	SafeWrite( file, &value, 4 );
	value = LittleFloatWrite( lods->mins[1] );
	SafeWrite( file, &value, 4 );
	value = LittleFloatWrite( lods->mins[2] );
	SafeWrite( file, &value, 4 );
	value = LittleFloatWrite( lods->maxs[0] );
	SafeWrite( file, &value, 4 );
	value = LittleFloatWrite( lods->maxs[1] );
	SafeWrite( file, &value, 4 );
	value = LittleFloatWrite( lods->maxs[2] );
	SafeWrite( file, &value, 4 );
	for ( i = 0; i < MAX_LODS; i++ ) {
		dist = LittleFloatWrite( lods->lods[i].distance );
		SafeWrite( file, &dist, 4 );
		SafeWrite( file, lods->lods[i].filename, strlen( lods->lods[i].filename ) + 1 );
	}
	collisionLod = LittleLong( lods->collisionLod );
	SafeWrite( file, &collisionLod, 4 );
	iValue = LittleLong( collmodel.numCollSurfs );
	SafeWrite( file, &iValue, 4 );
	for ( i = 0; i < collmodel.numCollSurfs; i++ ) {
		collSurf = &collmodel.collSurfs[i];
		iValue = LittleLong( collSurf->numTris );
		SafeWrite( file, &iValue, 4 );
		for ( j = 0; j < collSurf->numTris; j++ ) {
			tri = &collSurf->tris[j];
			v[0] = LittleFloatWrite( tri->plane[0] );
			v[1] = LittleFloatWrite( tri->plane[1] );
			v[2] = LittleFloatWrite( tri->plane[2] );
			v[3] = LittleFloatWrite( tri->plane[3] );
			SafeWrite( file, v, 16 );
			v[0] = LittleFloatWrite( tri->svec[0] );
			v[1] = LittleFloatWrite( tri->svec[1] );
			v[2] = LittleFloatWrite( tri->svec[2] );
			v[3] = LittleFloatWrite( tri->svec[3] );
			SafeWrite( file, v, 16 );
			v[0] = LittleFloatWrite( tri->tvec[0] );
			v[1] = LittleFloatWrite( tri->tvec[1] );
			v[2] = LittleFloatWrite( tri->tvec[2] );
			v[3] = LittleFloatWrite( tri->tvec[3] );
			SafeWrite( file, v, 16 );
		}
		v3[0] = LittleFloatWrite( collSurf->mins[0] );
		v3[1] = LittleFloatWrite( collSurf->mins[1] );
		v3[2] = LittleFloatWrite( collSurf->mins[2] );
		SafeWrite( file, v3, 12 );
		v3[0] = LittleFloatWrite( collSurf->maxs[0] );
		v3[1] = LittleFloatWrite( collSurf->maxs[1] );
		v3[2] = LittleFloatWrite( collSurf->maxs[2] );
		SafeWrite( file, v3, 12 );
		iValue = LittleLong( collSurf->boneIndex );
		SafeWrite( file, &iValue, 4 );
		iValue = LittleLong( collSurf->contents );
		SafeWrite( file, &iValue, 4 );
		iValue = LittleLong( collSurf->surfaceFlags );
		SafeWrite( file, &iValue, 4 );
	}
	for ( i = 0; i < MAX_LODS; i++ ) {
		if ( !lods->lods[i].filename[0] ) {
			break;
		}
		sNumsurfaces = surfNames[i].num;
#line 1909
		assert( sNumsurfaces == surfNames[i].num );
		sNumsurfaces = LittleShort( sNumsurfaces );
		SafeWrite( file, &sNumsurfaces, 2 );
		for ( j = 0; j < surfNames[i].num; j++ ) {
			SafeWrite( file, surfNames[i].names[j], strlen( surfNames[i].names[j] ) + 1 );
		}
	}
	for ( i = 0; i < model.numbones; i++ ) {
		bone = &model.bones[i];
		v3[0] = LittleFloatWrite( bone->mins[0] );
		v3[1] = LittleFloatWrite( bone->mins[1] );
		v3[2] = LittleFloatWrite( bone->mins[2] );
		SafeWrite( file, v3, 12 );
		v3[0] = LittleFloatWrite( bone->maxs[0] );
		v3[1] = LittleFloatWrite( bone->maxs[1] );
		v3[2] = LittleFloatWrite( bone->maxs[2] );
		SafeWrite( file, v3, 12 );
	}
	fclose( file );
}
