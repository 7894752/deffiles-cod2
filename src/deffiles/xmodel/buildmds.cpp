/*
===========================================================================
Call of Duty 2 converter plugins (2005) - source reconstruction.

===========================================================================
*/

// Read and build skeletal models, render surfaces and collision surfaces.

#include "skelmodel.h"
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <malloc.h>
#include <ctype.h>
#include "animationdata.h"
#include <windows.h>
#include <math.h>
#include <float.h>
#include "script.h"
#include "convert_value.h"
#include "assertive.h"
#include "common/q_round.h"
#include "../universal/com_math.h"
#include "../shared/model_byteorder.h"
#include "../universal/com_vector.h"

#define LittleFloatRead LittleFloatRead_Util

extern "C" char com_token[];
extern "C" const char *COM_Parse( const char * );
extern "C" char *strlower( char * );

bool VertsMatch( const ModelVert *, const ModelVert *, int );

#include "../shared/tangent_math.h"

#define VectorCompare( a, b ) Vec3Compare( a, b )
#define EQUAL_EPSILON 0.001f

#line 44
void TriangleTangents( const float *xyz0, const float *xyz1, const float *xyz2, const float *st0, const float *st1, const float *st2, vec3_t tangent, vec3_t binormal );

void CollVectors( const float *p0, const float *p1, const float *p2, float *plane, float *svec, float *tvec );

#include "../shared/tangentspace.h"

extern CollModel collmodel;
int platform;
char materialDir[256];
ConvertValue *convertValue = 0;

#line 58
/*
=============
Animation::Free
=============
*/
void Animation::Free() {
	int i;
	ModelSurface *surface;

	for ( i = 0; i < model.numframes; i++ ) {
		delete [] model.frames[i].bones;
	}
	delete [] model.nodeFrames;
	delete [] model.vertRemap;
	delete [] model.verts;
	delete [] model.vertsSaved;
	delete [] model.faces;
	delete [] model.frames;
	delete [] model.bones;
	delete [] model.fileToModel;
	surface = model.surfaces;
	for ( i = 0; i < model.numsurfaces; i++, surface++ ) {
		if ( surface->tris ) {
			delete [] surface->tris;
			surface->tris = 0;
		}
		if ( surface->verts ) {
			delete [] surface->verts;
			surface->verts = 0;
		}
	}
	delete [] model.surfaces;
	delete [] model.objectNames;
	delete [] model.materialNames;
	delete [] model.animToModel;
	memset( &model, 0, offsetof( AnimationData, file ) );
}

/*
=============
SkelModel::Free
=============
*/
void SkelModel::Free() {
	int i;
	ModelSurface *surface;

	for ( i = 0; i < model.numframes; i++ ) {
		delete[] model.poses[i].pose;
	}
	delete[] model.nodeFrames;
	delete[] model.vertRemap;
	delete[] model.verts;
	delete[] model.vertsSaved;
	delete[] model.faces;
	delete[] model.poses;
	delete[] model.bones;
	delete[] model.boneRemap;
	surface = model.surfaces;
	for ( i = 0; i < model.numsurfaces; i++, surface++ ) {
		if ( surface->tris ) {
			delete[] surface->tris;
			surface->tris = 0;
		}
		if ( surface->verts ) {
			delete[] surface->verts;
			surface->verts = 0;
		}
	}
	delete[] model.surfaces;
	delete[] model.objects;
	delete[] model.materials;
	delete[] model.animToModel;
	memset( &model, 0, sizeof( model ) );
}

/*
=============
SkelModel::LoadBoneControllers
=============
*/
void SkelModel::LoadBoneControllers( const char *text ) {
	numControllers = 0;
	while ( ( text = COM_Parse( text ) ) != 0 ) {
		if ( numControllers >= 8 ) {
			Error( "maximum bone controllers exceeded" );
		}
		strcpy( controllerNames[numControllers], com_token );
		strlower( controllerNames[numControllers] );
		text = COM_Parse( text );
		if ( !text ) {
			Error( "no bone controller name specified for %s", controllerNames[numControllers] );
		}
		strcpy( controllerTargets[numControllers], com_token );
		strlower( controllerTargets[numControllers] );
		numControllers++;
	}
}

/*
=============
SkelModel::LoadBoneStabilizers
=============
*/
void SkelModel::LoadBoneStabilizers( const char *text ) {
	numStabilizers = 0;
	while ( ( text = COM_Parse( text ) ) != 0 ) {
		if ( numStabilizers >= 2 ) {
			Error( "maximum bone stabilizers exceeded" );
		}
		strcpy( stabilizerNames[numStabilizers], com_token );
		strlower( stabilizerNames[numStabilizers] );
		text = COM_Parse( text );
		if ( !text ) {
			Error( "no bone stabilizer name specified for %s", stabilizerNames[numStabilizers] );
		}
		strcpy( stabilizerTargets[numStabilizers], com_token );
		strlower( stabilizerTargets[numStabilizers] );
		numStabilizers++;
	}
}

/*
=============
SkelModel::LoadObjects
=============
*/
void SkelModel::LoadObjects( Script *script ) {
	script->MatchToken( "NUMOBJECTS", true );
	int count = script->GetInteger( false );
	model.objects = new char[count][64];
	memset( model.objects, 0, count * sizeof( *model.objects ) );
	for ( model.numObjects = 0; count > 0; count-- ) {
		script->MatchToken( "OBJECT", true );
		char *object = model.objects[model.numObjects];
		script->GetInteger( false );
		memset( object, 0, sizeof( model.objects[0] ) );
		strncpy( object, script->GetToken( false ), sizeof( model.objects[0] ) - 1 );
		model.numObjects++;
	}
}

/*
=============
SkelModel::LogMessage
=============
*/
void SkelModel::LogMessage( const char *message ) {
	if ( errorLogName ) {
		if ( !errorLogFile ) {
			convertValue->AddDebugFile( errorLogName );
			errorLogFile = fopen( errorLogName, "wt" );
		}
#line 298
		assert( errorLogFile );
		fprintf( errorLogFile, "%s", message );
	}
}

/*
=============
SkelModel::ReadMaterialHeader
=============
*/
bool SkelModel::ReadMaterialHeader( MaterialHeader *header, FILE *f ) {
	if ( fread( header, sizeof( MaterialHeader ), 1, f ) != 1 ) {
		return false;
	}
	header->tag = 0;
	header->version = 0;
	header->us8 = LittleShort( header->us8 );
	header->usA = LittleShort( header->usA );
	header->f10 = LittleFloatRead( header->f10 );
	header->i18 = LittleLong( header->i18 );
	header->us16 = LittleShort( header->us16 );
	header->us1C = LittleShort( header->us1C );
	header->us1E = LittleShort( header->us1E );
	int bits;
	memcpy( &bits, &header->f20, sizeof( bits ) );
	header->f20 = LittleFloatRead( bits );
	header->surfaceFlags = LittleLong( header->surfaceFlags );
	header->contents = LittleLong( header->contents );
	return true;
}

/*
=============
InsertLanguageDirectory
=============
*/
static void InsertLanguageDirectory( int fullDirSize, const char *path, char *out ) {
	const char *main;
	int posIndex;

	main = strstr( path, "/main/" );
	if ( !main ) {
		I_strncpyz( out, path, fullDirSize );
		return;
	}
	main += 6;
	posIndex = main - path;
#line 361
	assert( posIndex + 1 <= fullDirSize );
	I_strncpyz( out, path, posIndex + 1 );
	I_strncpyz( out + posIndex, "english", fullDirSize - posIndex );
	posIndex += 7;
	I_strncpyz( out + posIndex, main - 1, fullDirSize - posIndex );
}

/*
=============
SkelModel::LoadMaterialHeader
=============
*/
bool SkelModel::LoadMaterialHeader( const char *name, MaterialHeader *header ) {
	char path[256];
	char localized[256];
	FILE *f;

	sprintf( path, "%s%s", materialDir, name );
	f = fopen( path, "rb" );
	if ( !f ) {
		I_strncpyz( localized, path, sizeof( path ) );
		InsertLanguageDirectory( sizeof( path ), localized, path );
		f = fopen( path, "rb" );
		if ( !f ) {
			Error( "Can't find material [%s] in directory '%s'", name, materialDir );
			return false;
		}
	}
	if ( !ReadMaterialHeader( header, f ) ) {
		fclose( f );
		printf( "*** WARNING: Error reading material [%s] ***\n", name );
		return false;
	}
	fclose( f );
	convertValue->AddSourceFile( path );
	return true;
}

/*
=============
SkelModel::UsesRadialNormals
=============
*/
bool SkelModel::UsesRadialNormals( const char *material, SkinOverride *overrides, int numOverrides ) {
	MaterialHeader header;
	const char *name;
	int i;

	name = material;
	if ( overrides && numOverrides ) {
		for ( i = 0; i < numOverrides; i++ ) {
			if ( !strcmp( overrides[i].material, material ) ) {
				name = overrides[i].skin;
				break;
			}
		}
	}
	if ( !LoadMaterialHeader( name, &header ) ) {
		return false;
	}
	return ( header.us16 >> 3 ) & 1;
}

/*
=============
SkelModel::ReadMaterials
=============
*/
void SkelModel::ReadMaterials( Script *script, SkinOverride *overrides, int numOverrides ) {
	int count, size, i;
	MaterialName *material;

	script->MatchToken( "NUMMATERIALS", true );
	count = script->GetInteger( false );
	size = ( numOverrides + count * 2 ) * sizeof( MaterialName );
	model.materials = new MaterialName[numOverrides + count * 2];
	memset( model.materials, 0, size );
	model.numMaterials = 0;
	for ( i = 0; i < count; i++ ) {
		script->MatchToken( "MATERIAL", true );
		material = &model.materials[model.numMaterials++];
		script->GetInteger( false );
		memset( material->name, 0, sizeof( material->name ) );
		strncpy( material->name, script->GetToken( false ), sizeof( material->name ) - 1 );
		strlower( material->name );
		if ( radialNormals ) {
			material->radialNormals = UsesRadialNormals( material->name, overrides, numOverrides );
		}
		script->GetToken( false );
		script->GetToken( false );
		script->MatchToken( "COLOR", true );
		script->GetFloat( false );
		script->GetFloat( false );
		script->GetFloat( false );
		script->GetFloat( false );
		script->MatchToken( "TRANSPARENCY", true );
		script->GetFloat( false );
		script->GetFloat( false );
		script->GetFloat( false );
		script->GetFloat( false );
		script->MatchToken( "AMBIENTCOLOR", true );
		script->GetFloat( false );
		script->GetFloat( false );
		script->GetFloat( false );
		script->GetFloat( false );
		script->MatchToken( "INCANDESCENCE", true );
		script->GetFloat( false );
		script->GetFloat( false );
		script->GetFloat( false );
		script->GetFloat( false );
		script->MatchToken( "COEFFS", true );
		script->GetFloat( false );
		script->GetFloat( false );
		script->MatchToken( "GLOW", true );
		script->GetFloat( false );
		script->GetInteger( false );
		script->MatchToken( "REFRACTIVE", true );
		script->GetInteger( false );
		script->GetFloat( false );
		script->MatchToken( "SPECULARCOLOR", true );
		script->GetFloat( false );
		script->GetFloat( false );
		script->GetFloat( false );
		script->GetFloat( false );
		script->MatchToken( "REFLECTIVECOLOR", true );
		script->GetFloat( false );
		script->GetFloat( false );
		script->GetFloat( false );
		script->GetFloat( false );
		script->MatchToken( "REFLECTIVE", true );
		script->GetFloat( false );
		script->GetFloat( false );
		script->MatchToken( "BLINN", true );
		script->GetFloat( false );
		script->GetFloat( false );
		script->MatchToken( "PHONG", true );
		script->GetFloat( false );
	}
}

/*
=============
FindImage
=============
*/
static MaterialName *FindImage( MaterialName *skins, int count, const char *name ) {
	int i = 0;
	if ( count > 0 ) {
		MaterialName *skin = skins;
		do {
			if ( !stricmp( name, skin->name ) ) {
				return skin;
			}
			i++;
			skin++;
		} while ( i < count );
	}
	return 0;
}

/*
=============
SkelModel::FindImage
=============
*/
MaterialName *SkelModel::FindImage( const char *name ) {
	return ::FindImage( model.materials, model.numMaterials, name );
}

/*
=============
Animation::LoadBones
=============
*/
void Animation::LoadBones( Script &script ) {
	int i, j, k;
	int parent, number;
	Bone *bone;
	char name[MODEL_NAME_LEN];
	script.MatchToken( "NUMBONES", true );
	model.numFileBones = script.GetInteger( false );
	model.numbones = model.numStabilizers + model.numControllers + model.numFileBones;
	if ( model.numbones > MAX_BONES ) {
		script.Error( "Too many bones in model.  Numbones (including bone controllers & bone stabilizers) cannot exceed %d.", MAX_BONES );
	}
	model.bones = new Bone[model.numbones];
	model.fileToModel = new int[model.numFileBones];
	for ( i = 0; i < model.numFileBones; i++ ) {
		model.fileToModel[i] = i;
	}
	memset( model.controllerUsed, 0, sizeof( model.controllerUsed ) );
	memset( model.stabilizerUsed, 0, sizeof( model.stabilizerUsed ) );
	bone = model.bones;
	for ( i = 0; i < model.numFileBones; i++, bone++ ) {
		script.MatchToken( "BONE", true );
		number = script.GetInteger( false );
		if ( number != i ) {
			script.Error( "Bone number %i out of sync", number );
		}
		parent = script.GetInteger( false );
		if ( parent < -1 || parent >= model.numFileBones ) {
			script.Error( "Parent bone out of range for bone %i", number );
		}
		if ( parent != -1 ) {
			parent = model.fileToModel[parent];
		}
		strncpy( name, script.GetString( false ), MODEL_NAME_LEN - 1 );
		strlower( name );
		for ( j = 0; j < model.numStabilizers; j++ ) {
			if ( !stricmp( name, model.stabilizerBone[j] ) ) {
				if ( parent == -1 ) {
					script.Error( "Bone stabilizers not allowed on root bone %s", model.stabilizerBone[j] );
				}
				bone->fileIndex = model.fileToModel[i];
				bone->parent = parent;
				bone->set = false;
				memset( bone->name, 0, MODEL_NAME_LEN );
				strncpy( bone->name, model.stabilizerName[j], MODEL_NAME_LEN - 1 );
				bone->stabilizer = 1;
				model.stabilizerUsed[j] = 1;
				for ( k = i; k < model.numFileBones; k++ ) {
					model.fileToModel[k]++;
				}
				parent = bone->fileIndex;
				bone++;
				for ( k = j + 1; k < model.numStabilizers; k++ ) {
					if ( !stricmp( bone->name, model.stabilizerBone[k] ) ) {
						script.Error( "More than one bone stabilizers on %s", model.stabilizerBone[k] );
					}
				}
				break;
			}
		}
		bone->fileIndex = model.fileToModel[i];
		bone->parent = parent;
		bone->set = false;
		bone->stabilizer = 0;
		memset( bone->name, 0, MODEL_NAME_LEN );
		strncpy( bone->name, name, MODEL_NAME_LEN - 1 );
		for ( j = 0; j < model.numControllers; j++ ) {
			if ( !stricmp( bone->name, model.controllerBone[j] ) ) {
				for ( k = i; k < model.numFileBones; k++ ) {
					model.fileToModel[k]++;
				}
				bone++;
				bone->fileIndex = model.fileToModel[i];
				bone->set = false;
				bone->parent = bone->fileIndex - 1;
				assert( (bone->parent >= 0) && (bone->parent < model.numbones) );

				bone->stabilizer = 0;
				memset( bone->name, 0, MODEL_NAME_LEN );
				strncpy( bone->name, model.controllerName[j], MODEL_NAME_LEN - 1 );
				strlower( bone->name );
				model.controllerUsed[j] = 1;
				for ( k = j + 1; k < model.numControllers; k++ ) {
					if ( !stricmp( bone->name, model.controllerBone[k] ) ) {
						script.Error( "More than one bone controller on %s", model.controllerBone[k] );
					}
				}
				break;
			}
		}
	}

	// Every requested helper must name an exported bone.
	for ( i = 0; i < model.numControllers; i++ ) {
		if ( !model.controllerUsed[i] ) {
			Error( "bone '%s' for bone controller '%s' not found", model.controllerBone[i], model.controllerName[i] );
		}
	}

	for ( i = 0; i < model.numStabilizers; i++ ) {
		if ( !model.stabilizerUsed[i] ) {
			Error( "bone '%s' for bone stabilizer '%s' not found", model.stabilizerBone[i], model.stabilizerName[i] );
		}
	}

	// Controllers and stabilizers also participate in name lookup.
	// Reject collisions after all of them have been inserted.
	bone = model.bones;
	for ( i = 0; i < model.numbones; i++, bone++ ) {
		for ( j = i + 1; j < model.numbones; j++ ) {
			if ( !stricmp( bone->name, model.bones[j].name ) ) {
				Error( "duplicate bone '%s'", bone->name );
			}
		}
	}
}

/*
=============
SkelModel::LoadBones
=============
*/
void SkelModel::LoadBones( Script *script ) {
	int i, j, k;
	int parent, number;
	ModelBone *bone;
	char name[MODEL_NAME_LEN];

	script->MatchToken( "NUMBONES", true );
	model.numRootBones = script->GetInteger( false );
	model.numbones = numStabilizers + numControllers + model.numRootBones;
	if ( model.numbones > MAX_BONES ) {
		script->Error( "Too many bones in model.  Numbones (including bone controllers & bone stabilizers) cannot exceed %d.", MAX_BONES );
	}
	model.bones = new ModelBone[model.numbones];
	model.boneRemap = new int[model.numRootBones];
	for ( i = 0; i < model.numRootBones; i++ ) {
		model.boneRemap[i] = i;
	}
	memset( controllerUsed, 0, sizeof( controllerUsed ) );
	memset( stabilizerUsed, 0, sizeof( stabilizerUsed ) );

	bone = model.bones;
	for ( i = 0; i < model.numRootBones; i++, bone++ ) {
		script->MatchToken( "BONE", true );
		number = script->GetInteger( false );
		if ( number != i ) {
			script->Error( "Bone number %i out of sync", number );
		}
		parent = script->GetInteger( false );
		if ( parent < -1 || parent >= model.numRootBones ) {
			script->Error( "Parent bone out of range for bone %i", number );
		}
		if ( parent != -1 ) {
			parent = model.boneRemap[parent];
		}
		strncpy( name, script->GetString( false ), MODEL_NAME_LEN - 1 );
		strlower( name );

		for ( j = 0; j < numStabilizers; j++ ) {
			if ( !stricmp( name, stabilizerNames[j] ) ) {
				if ( parent == -1 ) {
					script->Error( "Bone stabilizers not allowed on root bone %s", stabilizerNames[j] );
				}
				bone->index = model.boneRemap[i];
				bone->parent = parent;
				bone->set = false;
				memset( bone->name, 0, MODEL_NAME_LEN );
				strncpy( bone->name, stabilizerTargets[j], MODEL_NAME_LEN - 1 );
				bone->stabilizer = 1;
				stabilizerUsed[j] = 1;
				for ( k = i; k < model.numRootBones; k++ ) {
					model.boneRemap[k]++;
				}
				parent = bone->index;
				bone++;
				for ( k = j + 1; k < numStabilizers; k++ ) {
					if ( !stricmp( bone->name, stabilizerNames[k] ) ) {
						script->Error( "More than one bone stabilizers on %s", stabilizerNames[k] );
					}
				}
				break;
			}
		}

		bone->index = model.boneRemap[i];
		bone->parent = parent;
		bone->set = false;
		bone->stabilizer = 0;
		memset( bone->name, 0, MODEL_NAME_LEN );
		strncpy( bone->name, name, MODEL_NAME_LEN - 1 );

		for ( j = 0; j < numControllers; j++ ) {
			if ( !stricmp( bone->name, controllerNames[j] ) ) {
				for ( k = i; k < model.numRootBones; k++ ) {
					model.boneRemap[k]++;
				}
				bone++;
				bone->index = model.boneRemap[i];
				bone->set = false;
				bone->parent = bone->index - 1;
#line 646
				assert( (bone->parent >= 0) && (bone->parent < model.numbones) );
				bone->stabilizer = 0;
				memset( bone->name, 0, MODEL_NAME_LEN );
				strncpy( bone->name, controllerTargets[j], MODEL_NAME_LEN - 1 );
				strlower( bone->name );
				controllerUsed[j] = 1;
				for ( k = j + 1; k < numControllers; k++ ) {
					if ( !stricmp( bone->name, controllerNames[k] ) ) {
						script->Error( "More than one bone controller on %s", controllerNames[k] );
					}
				}
				break;
			}
		}
	}

	for ( i = 0; i < numControllers; i++ ) {
		if ( !controllerUsed[i] ) {
			Error( "bone '%s' for bone controller '%s' not found", controllerNames[i], controllerTargets[i] );
		}
	}
	for ( i = 0; i < numStabilizers; i++ ) {
		if ( !stabilizerUsed[i] ) {
			Error( "bone '%s' for bone stabilizer '%s' not found", stabilizerNames[i], stabilizerTargets[i] );
		}
	}
	bone = model.bones;
	for ( i = 0; i < model.numbones; i++, bone++ ) {
		for ( j = i + 1; j < model.numbones; j++ ) {
			if ( !stricmp( bone->name, model.bones[j].name ) ) {
				Error( "duplicate bone '%s'", bone->name );
			}
		}
	}
}

/*
=============
VertsMatch
=============
*/
bool VertsMatch( const ModelVert *a, const ModelVert *b, int tolerant ) {
	const Blend *blendA, *blendB;
	float tolerance;
	int i, j;

	if ( a->numbones != b->numbones ) {
		return false;
	}
	if ( !tolerant ) {
		tolerance = 0;
	} else if ( a->maxEdgeLength > b->maxEdgeLength ) {
		tolerance = a->maxEdgeLength;
	} else {
		tolerance = b->maxEdgeLength;
	}
	if ( Vec3DistanceSq( a->pos, b->pos ) > tolerance * tolerance * 0.0001f ) {
		return false;
	}
	blendA = a->blend;
	for ( i = 0; i < a->numbones; i++, blendA++ ) {
		blendB = b->blend;
		for ( j = 0; j < b->numbones; j++, blendB++ ) {
			if ( blendA->bone == blendB->bone ) {
				if ( fabs( blendA->weight - blendB->weight ) < 0.01f ) {
					break;
				}
				return false;
			}
		}
		if ( j == b->numbones ) {
			return false;
		}
	}
	return true;
}

/*
=============
SkelModel::FindVertex
=============
*/
int SkelModel::FindVertex( const ModelVert *vert ) {
	int i;

	for ( i = 0; i < model.numverts; i++ ) {
		ModelVert *other = &model.verts[i];

		if ( VertsMatch( vert, other, vert->merged || other->merged ) ) {
			return i;
		}
	}
	return model.numverts;
}

/*
=============
SkelModel::LogTriangle
=============
*/
void SkelModel::LogTriangle( ModelFace *face, const char *message ) {
#line 939
	assert( face );
	assert( model.objects );
	assert( model.materials );
	const char *objectName = model.objects[face->object];
	const char *materialName = model.materials[face->material].name;
	const ModelVert *v[3];
	v[0] = &model.verts[face->corners[0].index];
	v[1] = &model.verts[face->corners[1].index];
	v[2] = &model.verts[face->corners[2].index];

	LogMessage( va( "\nError:Triangle:%s\n", message ) );
	LogMessage( va( "Object:%s\n", objectName ) );
	LogMessage( va( "Material:%s\n", materialName ) );
	LogMessage( va( "Vert1:%f,%f,%f\n", v[0]->pos[0], v[0]->pos[1], v[0]->pos[2] ) );
	LogMessage( va( "Vert2:%f,%f,%f\n", v[1]->pos[0], v[1]->pos[1], v[1]->pos[2] ) );
	LogMessage( va( "Vert3:%f,%f,%f\n", v[2]->pos[0], v[2]->pos[1], v[2]->pos[2] ) );
	LogMessage( va( "ErrorEnd:Triangle:%s\n", message ) );
}

/*
=============
SkelModel::LogVertex
=============
*/
void SkelModel::LogVertex( ModelVert *vert, const char *message ) {
#line 962
	assert( vert );
	LogMessage( va( "\nError:Vertex:%s\n", message ) );
	LogMessage( va( "Offset:%f,%f,%f\n", vert->pos[0], vert->pos[1], vert->pos[2] ) );
	LogMessage( va( "ErrorEnd:Vertex:%s\n", message ) );
}

/*
=============
SkelModel::ReadFaces
=============
*/
void SkelModel::ReadFaces( Script *script ) {
	ModelFace *face;
	FaceCorner *corner;
	int i, j;

	script->MatchToken( "NUMFACES", true );
	model.numfaces = script->GetInteger( false );
	model.faces = new ModelFace[model.numfaces];
	face = model.faces;
	for ( i = 0; i < model.numfaces; i++ ) {
		script->MatchToken( "TRI", true );
		face->object = script->GetInteger( false );
		face->material = script->GetInteger( false );
		if ( face->material == -1 ) {
			script->Error( "Face with no material - xmodel needs to be re-exported" );
		}
		face->unused = script->GetInteger( false );
		face->bUsed = false;
		script->GetInteger( false );
		corner = face->corners;
		for ( j = 0; j < 3; j++, corner++ ) {
			int index;

			script->MatchToken( "VERT", true );
			index = script->GetInteger( false );
			if ( index < 0 || index >= model.numSourceVerts ) {
				script->Error( "Vertex index out of range" );
			}
			corner->index = index;
			script->MatchToken( "NORMAL", true );
			corner->normal[0] = script->GetFloat( false );
			corner->normal[1] = script->GetFloat( false );
			corner->normal[2] = script->GetFloat( false );
			if ( Vec3Normalize( corner->normal ) == 0.0f ) {
				script->Error( "Vertex normal is 0" );
			}
			script->MatchToken( "COLOR", true );
			corner->color[0] = script->GetFloat( false );
			corner->color[1] = script->GetFloat( false );
			corner->color[2] = script->GetFloat( false );
			corner->color[3] = script->GetFloat( false );
			const vec4_t unsetColor = { -1.0f, -1.0f, -1.0f, -1.0f };
			if ( Vec4Compare( corner->color, unsetColor ) ) {
				Vec4Set( corner->color, 1.0f, 1.0f, 1.0f, 1.0f );
			}
			script->MatchToken( "UV", true );
			script->GetInteger( false );
			corner->st[0] = script->GetFloat( false );
			corner->st[1] = script->GetFloat( false );
		}
		face++;
	}
}

/*
=============
SkelModel::CalculateFaceTangents
=============
*/
void SkelModel::CalculateFaceTangents() {
	ModelFace *face;
	int i, j;
	float plane[4];
	const float *p[3];
	const float *st[3];

	for ( i = 0; i < model.numfaces; i++ ) {
		face = &model.faces[i];
		for ( j = 0; j < 3; ++j ) {
			p[j] = model.verts[face->corners[j].index].pos;
			st[j] = face->corners[j].st;
		}
		TriangleTangents( p[0], p[1], p[2], st[0], st[1], st[2], face->tangent, face->binormal );

		const bool needsBasis = VectorCompare( face->tangent, vec3_origin ) ||
		                        VectorCompare( face->binormal, vec3_origin );
		if ( needsBasis && ( Vec2LengthSq( face->corners[0].st ) ||
		                     Vec2LengthSq( face->corners[1].st ) ||
		                     Vec2LengthSq( face->corners[2].st ) ) ) {
			LogTriangle( face, "Texture stretching" );
		}

		if ( !needsBasis || PlaneFromPoints( plane, p[0], p[1], p[2] ) ) {
			if ( needsBasis ) {
				PerpendicularVector( plane, face->tangent );
				Vec3Cross( plane, face->tangent, face->binormal );
			}
#line 1082
			assert( fabs( Vec3LengthSq( face->tangent ) - 1 ) < EQUAL_EPSILON );
			assert( fabs( Vec3LengthSq( face->binormal ) - 1 ) < EQUAL_EPSILON );
		} else {
			LogTriangle( face, "Degenerate triangle" );
			for ( j = i + 1; j < model.numfaces; j++ ) {
				model.faces[j - 1] = model.faces[j];
			}
			model.numfaces--;
			i--; // Recheck the face shifted into this slot.
		}
	}
}

/*
=============
Animation::LoadBasePose
=============
*/
void Animation::LoadBasePose( Script &script ) {
	int i;
	BoneFrame *originBone = 0;
	model.numframes = 1;
	model.frames = new Frame[1];
	model.frames[0].bones = new BoneFrame[model.numbones];
	for ( i = 0; i < model.numbones; i++ ) {
		model.frames[0].bones[i].set = 0;
	}
	for ( i = 0; i < model.numFileBones; i++ ) {
		script.MatchToken( "BONE", true );
		if ( script.GetInteger( false ) != i ) {
			script.Error( "Bone number out of sync" );
		}
		BoneFrame *bone = &model.frames[0].bones[model.fileToModel[i]];
		bone->set = 1;
		script.MatchToken( "OFFSET", true );
		script.GetVector( bone->offset, false );
		script.MatchToken( "SCALE", true );
		script.GetVector( bone->scale, false );
		script.MatchToken( "X", true );
		script.GetVector( bone->axis[0], false );
		script.MatchToken( "Y", true );
		script.GetVector( bone->axis[1], false );
		script.MatchToken( "Z", true );
		script.GetVector( bone->axis[2], false );
	}
	if ( model.numStabilizers ) {
		for ( i = 0; i < model.numbones; i++ ) {
			if ( !stricmp( model.bones[i].name, "tag_origin" ) ) {
				originBone = &model.frames[0].bones[i];
				break;
			}
		}
		if ( !originBone ) {
			script.Error( "Model does not have a tag_origin bone" );
		}
	}
	for ( i = 0; i < model.numbones; i++ ) {
		BoneFrame *bone = &model.frames[0].bones[i];
		if ( !bone->set ) {
			assert( i != model.numbones - 1 );
			if ( model.bones[i].stabilizer ) {
				BoneFrame *parent = &model.frames[0].bones[model.bones[i].parent];
				VectorCopy( parent->offset, bone->offset );
				VectorCopy( parent->scale, bone->scale );
				AxisCopy( originBone->axis, bone->axis );
			} else {
				BoneFrame *next = &model.frames[0].bones[i + 1];
				VectorCopy( next->offset, bone->offset );
				VectorCopy( next->scale, bone->scale );
				AxisCopy( next->axis, bone->axis );
			}
		}
	}
}

/*
=============
SkelModel::ReadBasePose
=============
*/
void SkelModel::ReadBasePose( Script *script ) {
	BonePose *pose;
	BonePose *tagPose = 0;
	int i;

	model.numframes = 1;
	model.poses = new BonePoses[1];
	model.poses[0].pose = new BonePose[model.numbones];
	for ( i = 0; i < model.numbones; i++ ) {
		model.poses[0].pose[i].set = 0;
	}
	for ( i = 0; i < model.numRootBones; i++ ) {
		script->MatchToken( "BONE", true );
		if ( script->GetInteger( false ) != i ) {
			script->Error( "Bone number out of sync" );
		}
		pose = &model.poses[0].pose[model.boneRemap[i]];
		pose->set = 1;
		script->MatchToken( "OFFSET", true );
		script->GetVector( pose->origin, false );
		script->MatchToken( "SCALE", true );
		script->GetVector( pose->scale, false );
		script->MatchToken( "X", true );
		script->GetVector( pose->axis[0], false );
		script->MatchToken( "Y", true );
		script->GetVector( pose->axis[1], false );
		script->MatchToken( "Z", true );
		script->GetVector( pose->axis[2], false );
	}
	if ( numStabilizers ) {
		for ( i = 0; i < model.numbones; i++ ) {
			if ( !stricmp( model.bones[i].name, "tag_origin" ) ) {
				tagPose = &model.poses[0].pose[i];
				break;
			}
		}
		if ( !tagPose ) {
			script->Error( "Model does not have a tag_origin bone" );
		}
	}
	for ( i = 0; i < model.numbones; i++ ) {
		pose = &model.poses[0].pose[i];
		if ( pose->set ) {
			continue;
		}
#line 1426
		assert( i != model.numbones - 1 );
		if ( model.bones[i].stabilizer ) {
			BonePose *parentPose = &model.poses[0].pose[model.bones[i].parent];

			VectorCopy( parentPose->origin, pose->origin );
			VectorCopy( parentPose->scale, pose->scale );
			AxisCopy( tagPose->axis, pose->axis );
		} else {
			BonePose *nextPose = &model.poses[0].pose[i + 1];

			VectorCopy( nextPose->origin, pose->origin );
			VectorCopy( nextPose->scale, pose->scale );
			AxisCopy( nextPose->axis, pose->axis );
		}
	}
}

/*
=============
SkelModel::VertsEqual
=============
*/
bool SkelModel::VertsEqual( int a, int b ) {
	float tolerance;
	int i;

	if ( a == b ) {
		return true;
	}
	if ( model.verts[a].numbones != model.verts[b].numbones ) {
		return false;
	}
	if ( model.verts[a].numbones == 1 ) {
		tolerance = 0.2f * 0.2f;
	} else {
		tolerance = 0.001f * 0.001f;
	}
	if ( Vec3DistanceSq( model.verts[a].pos, model.verts[b].pos ) > tolerance ) {
		return false;
	}
	for ( i = 0; i < model.verts[a].numbones; i++ ) {
		if ( model.verts[a].blend[i].bone != model.verts[b].blend[i].bone || model.verts[a].blend[i].weight != model.verts[b].blend[i].weight ) {
			return false;
		}
	}
	return true;
}

/*
=============
SkelModel::AddSurfaceVert
=============
*/
#line 1556
int SkelModel::AddSurfaceVert( ModelSurface *surf, FaceCorner *corner, int object, int material, const float *tangent, const float *binormal ) {
	SurfVert *surfVert, *newVerts;
	vec3_t normal;
	float tolerance, normalTolerance;
	int vertIndex, bone;
	int i;
	float st[2];
	float delta[2];
	unsigned char color[4];

	vertIndex = corner->index;
	st[0] = corner->st[0];
	st[1] = corner->st[1];
	if ( model.materials[material].radialNormals ) {
		normal[0] = model.verts[vertIndex].pos[0] - radialOrigin[0];
		normal[1] = model.verts[vertIndex].pos[1] - radialOrigin[1];
		normal[2] = model.verts[vertIndex].pos[2] - radialOrigin[2];
		Vec3Normalize( normal );
	} else {
		normal[0] = corner->normal[0];
		normal[1] = corner->normal[1];
		normal[2] = corner->normal[2];
	}
	if ( !viewmodel && model.verts[vertIndex].numbones == 1 ) {
		bone = model.verts[vertIndex].blend[0].bone;
	} else {
		bone = -1;
	}
	color[0] = (unsigned char)( max( 0.0f, min( 1.0f, corner->color[0] ) ) * 255.0f );
	color[1] = (unsigned char)( max( 0.0f, min( 1.0f, corner->color[1] ) ) * 255.0f );
	color[2] = (unsigned char)( max( 0.0f, min( 1.0f, corner->color[2] ) ) * 255.0f );
	color[3] = (unsigned char)( max( 0.0f, min( 1.0f, corner->color[3] ) ) * 255.0f );
	if ( model.verts[vertIndex].merged ) {
		tolerance = 0.01f;
		normalTolerance = 0.01f;
	} else {
		tolerance = 1e-5f;
		normalTolerance = 1.0f / 255;
	}
	surfVert = surf->verts;
#line 1556
	assert( surf->numverts <= surf->maxnumverts );
	if ( surf->numverts == surf->maxnumverts ) {
		surf->maxnumverts = surf->maxnumverts ? surf->maxnumverts * 2 : 64;
		newVerts = new SurfVert[surf->maxnumverts];
		if ( surfVert ) {
			memcpy( newVerts, surfVert, surf->numverts * sizeof( SurfVert ) );
			delete[] surfVert;
		}
		surf->verts = newVerts;
		surfVert = newVerts;
	}
	for ( i = 0; i < surf->numverts; i++, surfVert++ ) {
		delta[0] = fabs( surfVert->st[0] - st[0] );
		delta[1] = fabs( surfVert->st[1] - st[1] );

		if ( !VertsEqual( surfVert->index, vertIndex ) ) {
			continue;
		}
		if ( delta[0] > tolerance || delta[1] > tolerance ) {
			continue;
		}
		if ( Vec3Distance( surfVert->normal, normal ) > normalTolerance ) {
			continue;
		}
		if ( *(int *)surfVert->color != *(int *)color ) {
			continue;
		}
		if ( Vec3Dot( surfVert->tangent, tangent ) < 0 ) {
			continue;
		}
		if ( Vec3Dot( surfVert->binormal, binormal ) < 0 ) {
			continue;
		}
		if ( surfVert->bone != bone ) {
			surfVert->bone = -1;
		}
		return i;
	}
	surfVert->index = vertIndex;
	surfVert->bone = bone;
	Vec3Copy( model.verts[vertIndex].pos, surfVert->pos );
	surfVert->st[0] = st[0];
	surfVert->st[1] = st[1];
	*(int *)surfVert->color = *(int *)color;
	Vec3Copy( normal, surfVert->normal );
	Vec3Copy( tangent, surfVert->tangent );
	Vec3Copy( binormal, surfVert->binormal );
	surf->numverts++;
	return i;
}

/*
=============
ModelSurface::ResolveVertexBones
=============
*/
int ModelSurface::ResolveVertexBones() {
	int changed = 0;
	int i;

	for ( i = 0; i < numtris; i++ ) {
		if ( verts[tris[i].index[0]].bone != verts[tris[i].index[1]].bone || verts[tris[i].index[0]].bone != verts[tris[i].index[2]].bone ) {
			verts[tris[i].index[0]].bone = -1;
			verts[tris[i].index[1]].bone = -1;
			verts[tris[i].index[2]].bone = -1;
			changed = 1;
		}
	}
	return changed;
}

/*
=============
SkelModel::AddSurface
=============
*/
ModelSurface *SkelModel::AddSurface( int material, int bone ) {
	ModelSurface *surfaces;
	ModelSurface *surf;
	int i;

	if ( model.numsurfaces == model.maxsurfaces ) {
		model.maxsurfaces *= 2;
		surfaces = new ModelSurface[model.maxsurfaces];
		for ( i = 0; i < model.numsurfaces; i++ ) {
			surfaces[i] = model.surfaces[i];
		}
		delete[] model.surfaces;
		model.surfaces = surfaces;
	}
	surf = &model.surfaces[model.numsurfaces];
	memset( surf, 0, sizeof( *surf ) );
	surf->material = material;
	surf->boneIndex = bone;
	model.numsurfaces++;
	return surf;
}

/*
=============
SurfVertToCorner
=============
*/
static void SurfVertToCorner( const SurfVert *vert, FaceCorner *corner ) {
	corner->index = vert->index;
	Vec2Copy( vert->st, corner->st );  // Dead-code reconstruction (not original source). The map names the two-component helper. The corner conversion copies these two texture coordinates.
	VectorCopy( vert->normal, corner->normal );
	corner->color[0] = vert->color[0] * ( 1.0f / 255 );
	corner->color[1] = vert->color[1] * ( 1.0f / 255 );
	corner->color[2] = vert->color[2] * ( 1.0f / 255 );
	corner->color[3] = vert->color[3] * ( 1.0f / 255 );
	corner->next = 0;
	corner->prev = 0;
}

/*
=============
CompareSurfaces
=============
*/
static int CompareSurfaces( const void *a, const void *b ) {
	return ( (const ModelSurface *)a )->numtris - ( (const ModelSurface *)b )->numtris;
}

/*
=============
SkelModel::CalculateBounds
=============
*/
void SkelModel::CalculateBounds( ModelInfo *info ) {
	vec3_t mins, maxs, size, delta, local;
	float inverse[3][3];
	BonePose *pose;
	float radius, length, diagonal;
	int i;

	if ( model.numverts == 3 ) {
		Vec3Clear( info->mins );
		Vec3Clear( info->maxs );
		return;
	}
	if ( model.numbones > 1 ) {
		printf( "*** WARNING: Calculating bounds on a model with more than 1 bone\n" );
	}
	pose = model.poses[0].pose;
	mins[0] = FLT_MAX;
	mins[1] = FLT_MAX;
	mins[2] = FLT_MAX;
	maxs[0] = -FLT_MAX;
	maxs[1] = -FLT_MAX;
	maxs[2] = -FLT_MAX;
	radius = 0;
	for ( i = 0; i < model.numverts; i++ ) {
		Vec3Sub( model.verts[i].pos, pose->origin, delta );
		MatrixTranspose( pose->axis, inverse );
		MatrixTransformVector( delta, inverse, local );
		AddPointToBounds( local, mins, maxs );
		length = Vec3Length( local );
		if ( radius < length ) {
			radius = length;
		}
	}
	Vec3Sub( maxs, mins, size );
	if ( radius > 32 ) {
		diagonal = Vec3Length( size );
		if ( diagonal * 1.732f < radius ) {
			printf( "actual mins/maxs (%g %g %g) (%g %g %g)\n", mins[0], mins[1], mins[2], maxs[0], maxs[1], maxs[2] );
			printf( "actual size (%g %g %g) radius %g\n", size[0], size[1], size[2], diagonal * 0.5f );
			printf( "rotation invariant radius %g\n", radius );
			Error( "auto-generated rotation invariant bounds far exceed physical bounds; model should be exported closer to the root bone\n" );
		}
	}
	Vec3Set( info->mins, -radius, -radius, -radius );
	Vec3Set( info->maxs, radius, radius, radius );
}

/*
=============
SkelModel::CalculateSurfaceTangents
=============
*/
void SkelModel::CalculateSurfaceTangents() {
	static unsigned short triIndices[0x80000];
	TangentSpaceSources sources;
	ModelSurface *surf;
	SurfVert *vert;
	int surfIndex, vertIndex, index, k;

	sources.xyzStride = sizeof( SurfVert );
	sources.normalStride = sizeof( SurfVert );
	sources.stStride = sizeof( SurfVert );
	sources.tangentStride = sizeof( SurfVert );
	sources.binormalStride = sizeof( SurfVert );
	for ( surfIndex = 0; surfIndex < model.numsurfaces; surfIndex++ ) {
		surf = &model.surfaces[surfIndex];
		vert = surf->verts;
		sources.xyz = vert->pos;
		sources.normal = vert->normal;
		sources.st = vert->st;
		sources.tangent = vert->tangent;
		sources.binormal = vert->binormal;
		for ( k = 0; k < surf->numtris; k++ ) {
			triIndices[k * 3] = (unsigned short)surf->tris[k].index[0];
			triIndices[k * 3 + 1] = (unsigned short)surf->tris[k].index[1];
			triIndices[k * 3 + 2] = (unsigned short)surf->tris[k].index[2];
		}
		for ( vertIndex = 0; vertIndex < surf->numverts; vertIndex++ ) {
#line 2031
			assert( fabs( Vec3LengthSq( surf->verts[vertIndex].normal ) - 1 ) < EQUAL_EPSILON );
			Vec3Set( surf->verts[vertIndex].tangent, FLT_MAX, FLT_MAX, FLT_MAX );
			Vec3Set( surf->verts[vertIndex].binormal, -FLT_MAX, -FLT_MAX, -FLT_MAX );
			for ( index = 0; index < surf->numtris * 3; index++ ) {
				if ( triIndices[index] == vertIndex ) {
					break;
				}
			}
#line 2039
			assert( index < surf->numtris * 3 );
		}
		CalculateTangentSpace( &sources, surf->numverts, triIndices, surf->numtris * 3 );
		for ( vertIndex = 0; vertIndex < surf->numverts; vertIndex++ ) {
			vert = &surf->verts[vertIndex];
			if ( VectorCompare( vert->tangent, vec3_origin ) || VectorCompare( vert->binormal, vec3_origin ) ) {
				LogVertex( &model.verts[vert->index], "Invalid tangent space" );
				PerpendicularVector( vert->normal, vert->tangent );
				Vec3Cross( vert->normal, vert->tangent, vert->binormal );
			}
#line 2054
			assert( fabs( Vec3LengthSq( vert->normal ) - 1 ) < EQUAL_EPSILON );
			assert( fabs( Vec3LengthSq( vert->tangent ) - 1 ) < EQUAL_EPSILON );
			assert( fabs( Vec3LengthSq( vert->binormal ) - 1 ) < EQUAL_EPSILON );
			assert( fabs( Vec3Dot( vert->normal, vert->tangent ) ) < EQUAL_EPSILON );
			assert( fabs( Vec3Dot( vert->tangent, vert->binormal ) ) < EQUAL_EPSILON );
			assert( fabs( Vec3Dot( vert->binormal, vert->normal ) ) < EQUAL_EPSILON );
		}
	}
}

/*
=============
SkelModel::GetMaterialContents
=============
*/
void SkelModel::GetMaterialContents( const char *material, int *contents, int *surfaceFlags, SkinOverride *overrides, int numOverrides ) {
	MaterialHeader header;
	const char *name;
	int i;

	name = material;
	if ( overrides && numOverrides ) {
		for ( i = 0; i < numOverrides; i++ ) {
			if ( overrides[i].used && !strcmp( overrides[i].material, material ) ) {
				name = overrides[i].skin;
				break;
			}
		}
	}
	if ( LoadMaterialHeader( name, &header ) ) {
		*contents = header.contents;
		*surfaceFlags = header.surfaceFlags;
	} else {
		*contents = 1;
		*surfaceFlags = 0;
	}
}

/*
=============
SkelModel::IsDegenerateTriangle
=============
*/
bool SkelModel::IsDegenerateTriangle( int i0, int i1, int i2 ) {
	float cosAngle;
	vec3_t e[3];
	const ModelVert *v[3];

	cosAngle = cos( 0.1f * 3.14159265358979323846f / 180.0f );
	if ( i0 == i1 || i0 == i2 || i1 == i2 ) {
		return true;
	}
	v[0] = &model.verts[i0];
	v[1] = &model.verts[i1];
	v[2] = &model.verts[i2];
	Vec3Sub( v[1]->pos, v[0]->pos, e[0] );
	if ( Vec3Normalize( e[0] ) < 0.001f ) {
		return true;
	}
	Vec3Sub( v[2]->pos, v[1]->pos, e[1] );
	if ( Vec3Normalize( e[1] ) < 0.001f ) {
		return true;
	}
	Vec3Sub( v[0]->pos, v[2]->pos, e[2] );
	if ( Vec3Normalize( e[2] ) < 0.001f ) {
		return true;
	}
	if ( Vec3Dot( e[0], e[1] ) <= -cosAngle ) {
		return true;
	}
	if ( Vec3Dot( e[1], e[2] ) <= -cosAngle ) {
		return true;
	}
	if ( DotProduct( e[0], e[2] ) <= -cosAngle ) {
		return true;
	}
	return false;
}

/*
=============
SkelModel::AddCollisionTriangle
=============
*/
void SkelModel::AddCollisionTriangle( CollSurface *collSurf, int v0, int v1, int v2 ) {
	ModelVert *loadVerts[3];
	BonePose *bonePose;
	float axis[3][3];
	float points[3][3];
	float delta[3];
	CollTri *tri;
	CollTri *newTris;
	bool validPlane;
	int vertIndex;

	loadVerts[0] = &model.verts[v0];
	loadVerts[1] = &model.verts[v1];
	loadVerts[2] = &model.verts[v2];
	bonePose = &model.poses[0].pose[collSurf->boneIndex];
	MatrixTranspose( bonePose->axis, axis );
	for ( vertIndex = 0; vertIndex < 3; vertIndex++ ) {
		ModelVert *vert = loadVerts[vertIndex];
#line 2187
		assert( loadVerts[vertIndex]->blend[0].bone == collSurf->boneIndex );
		delta[0] = vert->pos[0] - bonePose->origin[0];
		delta[1] = vert->pos[1] - bonePose->origin[1];
		delta[2] = vert->pos[2] - bonePose->origin[2];
		MatrixTransformVector( delta, axis, points[vertIndex] );
		if ( collSurf->mins[0] > points[vertIndex][0] ) {
			collSurf->mins[0] = points[vertIndex][0];
		}
		if ( collSurf->maxs[0] < points[vertIndex][0] ) {
			collSurf->maxs[0] = points[vertIndex][0];
		}
		if ( collSurf->mins[1] > points[vertIndex][1] ) {
			collSurf->mins[1] = points[vertIndex][1];
		}
		if ( collSurf->maxs[1] < points[vertIndex][1] ) {
			collSurf->maxs[1] = points[vertIndex][1];
		}
		if ( collSurf->mins[2] > points[vertIndex][2] ) {
			collSurf->mins[2] = points[vertIndex][2];
		}
		if ( collSurf->maxs[2] < points[vertIndex][2] ) {
			collSurf->maxs[2] = points[vertIndex][2];
		}
	}
	if ( collSurf->numTris == collSurf->maxTris ) {
		collSurf->maxTris *= 2;
		newTris = new CollTri[collSurf->maxTris];
		memcpy( newTris, collSurf->tris, collSurf->numTris * sizeof( CollTri ) );
		delete[] collSurf->tris;
		collSurf->tris = newTris;
	}
	tri = &collSurf->tris[collSurf->numTris++];
	validPlane = PlaneFromPoints( tri->plane, points[0], points[1], points[2] ) != 0;
#line 2223
	assert( validPlane );
	CollVectors( points[0], points[1], points[2], tri->plane, tri->svec, tri->tvec );
}

/*
=============
SkelModel::FindCollSurface
=============
*/
int SkelModel::FindCollSurface( CollModel *cm, int bone, int contents, int surfaceFlags ) {
	CollSurface *surf, *newSurfs;
	int i, index;

	for ( i = 0; i < cm->numCollSurfs; i++ ) {
		surf = &cm->collSurfs[i];
		if ( surf->boneIndex == bone && surf->contents == contents && surf->surfaceFlags == surfaceFlags ) {
			return i;
		}
	}
	if ( cm->numCollSurfs == cm->maxCollSurfs ) {
		cm->maxCollSurfs *= 2;
		newSurfs = new CollSurface[cm->maxCollSurfs];
		memcpy( newSurfs, cm->collSurfs, cm->numCollSurfs * sizeof( CollSurface ) );
		delete[] cm->collSurfs;
		cm->collSurfs = newSurfs;
	}
	index = cm->numCollSurfs++;
	surf = &cm->collSurfs[index];
	surf->numTris = 0;
	surf->maxTris = 64;
	surf->tris = new CollTri[64];
	surf->mins[0] = FLT_MAX;
	surf->mins[1] = FLT_MAX;
	surf->mins[2] = FLT_MAX;
	surf->maxs[0] = -FLT_MAX;
	surf->maxs[1] = -FLT_MAX;
	surf->maxs[2] = -FLT_MAX;
	surf->boneIndex = bone;
	surf->contents = contents;
	surf->surfaceFlags = surfaceFlags;
	return index;
}

/*
=============
SkelModel::BuildCollisionModel
=============
*/
void SkelModel::BuildCollisionModel( CollModel *cm, SkinOverride *overrides, int numOverrides ) {
	ModelSurface *surf;
	const ModelVert *vert0, *vert1, *vert2;
	int i, k, v0, v1, v2, bone, contents, surfaceFlags, index;
	int bones[3];

	cm->numCollSurfs = 0;
	cm->maxCollSurfs = 64;
	cm->collSurfs = new CollSurface[64];
	for ( i = 0; i < model.numsurfaces; i++ ) {
		surf = &model.surfaces[i];
		GetMaterialContents( model.materials[surf->material].name, &contents, &surfaceFlags, overrides, numOverrides );
		for ( k = 0; k < surf->numtris; k++ ) {
			v0 = surf->verts[surf->tris[k].index[0]].index;
			v1 = surf->verts[surf->tris[k].index[1]].index;
			v2 = surf->verts[surf->tris[k].index[2]].index;
			vert0 = &model.verts[v0];
			vert1 = &model.verts[v1];
			vert2 = &model.verts[v2];
			if ( vert0->numbones > 1 || vert1->numbones > 1 || vert2->numbones > 1 ) {
				bone = -1;
			} else {
				bones[0] = vert0->blend[0].bone;
				bones[1] = vert1->blend[0].bone;
				bones[2] = vert2->blend[0].bone;
				if ( bones[0] != bones[1] || bones[0] != bones[2] ) {
					bone = -1;
				} else {
					bone = bones[0];
				}
			}
			if ( bone < 0 ) {
				Error( "Can not have deforming triangles on collision LOD\n" );
			}
			if ( IsDegenerateTriangle( v0, v1, v2 ) ) {
				Error( "Degenerate tri on collision LOD\n" );
			}
			index = FindCollSurface( cm, bone, contents, surfaceFlags );
			AddCollisionTriangle( &cm->collSurfs[index], v0, v1, v2 );
		}
	}
}

/*
=============
SkelModel::TransformNormalsToBones
=============
*/
void SkelModel::TransformNormalsToBones() {
	ModelSurface *surf;
	float axis[3][3];
	vec3_t vecs[3];
	int i, j;

	for ( i = 0, surf = model.surfaces; i < model.numsurfaces; i++, surf++ ) {
		for ( j = 0; j < surf->numverts; j++ ) {
#line 2343
			assert( model.verts[surf->verts[j].index].numbones > 0 );
			MatrixTranspose( model.poses[0].pose[model.verts[surf->verts[j].index].blend[0].bone].axis, axis );
			MatrixTransformVector( surf->verts[j].tangent, axis, vecs[0] );
			MatrixTransformVector( surf->verts[j].binormal, axis, vecs[1] );
			MatrixTransformVector( surf->verts[j].normal, axis, vecs[2] );
			Vec3Copy( vecs[0], surf->verts[j].tangent );
			Vec3Copy( vecs[1], surf->verts[j].binormal );
			Vec3Copy( vecs[2], surf->verts[j].normal );
		}
	}
}

/*
=============
SkelModel::CheckSurfaceTexCoords
=============
*/
void SkelModel::CheckSurfaceTexCoords() {
	ModelSurface *surf = model.surfaces;
	for ( int s = 0; s < model.numsurfaces; s++, surf++ ) {
		surf->state = 0;
		if ( !surf->numverts ) continue;
		int i, j;
		for ( i = 1; i < surf->numverts; i++ ) {
			for ( j = 0; j < i; j++ ) {
				if ( Vec3CompareEpsilon( model.verts[surf->verts[i].index].pos, model.verts[surf->verts[j].index].pos ) ) {
					float delta[2];
					delta[0] = fabs( surf->verts[i].st[0] - surf->verts[j].st[0] );
					delta[1] = fabs( surf->verts[i].st[1] - surf->verts[j].st[1] );
					if ( delta[0] < 0.01f ) {
						if ( fabs( delta[1] - 1.0f ) < 0.01f ) {
							surf->state = 2;
							goto nextSurface;
						}
					} else if ( delta[1] < 0.01f ) {
						if ( fabs( delta[0] - 1.0f ) < 0.01f ) {
							surf->state = 2;
							goto nextSurface;
						}
					}
				}
			}
		}
		float mins[2], maxs[2];
		mins[0] = maxs[0] = surf->verts[0].st[0];
		mins[1] = maxs[1] = surf->verts[0].st[1];
		for ( i = 1; i < surf->numverts; i++ ) {
			if ( mins[0] > surf->verts[i].st[0] ) mins[0] = surf->verts[i].st[0];
			else if ( maxs[0] < surf->verts[i].st[0] ) maxs[0] = surf->verts[i].st[0];
			if ( mins[1] > surf->verts[i].st[1] ) mins[1] = surf->verts[i].st[1];
			else if ( maxs[1] < surf->verts[i].st[1] ) maxs[1] = surf->verts[i].st[1];
		}
		int floorU = FloorToInt( mins[0] ), floorV = FloorToInt( mins[1] );
		int ceilU = CeilToInt( maxs[0] ), ceilV = CeilToInt( maxs[1] );
		if ( ceilU <= floorU + 1 && ceilV <= floorV + 1 ) {
			if ( floorU || floorV ) {
				for ( i = 0; i < surf->numverts; i++ ) {
					surf->verts[i].st[0] -= floorU;
					surf->verts[i].st[1] -= floorV;
				}
			}
			continue;
		}
		int offsetU = FloorToInt( (mins[0] + maxs[0]) * 0.5f );
		int offsetV = FloorToInt( (mins[1] + maxs[1]) * 0.5f );
		if ( offsetU || offsetV ) {
			for ( i = 0; i < surf->numverts; i++ ) {
				surf->verts[i].st[0] -= offsetU;
				surf->verts[i].st[1] -= offsetV;
			}
			mins[0] -= offsetU;
			maxs[0] -= offsetU;
			mins[1] -= offsetV;
			maxs[1] -= offsetV;
		}
		if ( mins[0] >= -0.003f && maxs[0] <= 1.003f && mins[1] >= -0.003f && maxs[1] <= 1.003f ) {
			for ( i = 0; i < surf->numverts; i++ ) {
				if ( surf->verts[i].st[0] < 0 ) surf->verts[i].st[0] = 0;
				else if ( surf->verts[i].st[0] > 1 ) surf->verts[i].st[0] = 1;
				if ( surf->verts[i].st[1] < 0 ) surf->verts[i].st[1] = 0;
				else if ( surf->verts[i].st[1] > 1 ) surf->verts[i].st[1] = 1;
			}
		} else if ( mins[0] >= -0.05f && maxs[0] <= 1.05f && mins[1] >= -0.05f && maxs[1] <= 1.05f ) {
			printf( "*** WARNING: surface %s appears to be accidentally tiling, it probably has vertices too close to the edge\n", model.materials[surf->material].name );
			surf->state = 1;
		} else {
			surf->state = 2;
		}
	nextSurface: ;
	}
}

/*
=============
SkelModel::CheckVertexRoots
=============
*/
void SkelModel::CheckVertexRoots() {
	ModelVert *vert = model.verts;
	for ( int i = 0; i < model.numverts; i++, vert++ ) {
#line 2503
		assert( vert->numbones > 0 );
		Blend *blend = vert->blend;
		int root = blend->bone;
		while ( model.bones[root].parent >= 0 )
			root = model.bones[root].parent;
		blend++;
		for ( int j = 1; j < vert->numbones; j++, blend++ ) {
			int bone = blend->bone;
			while ( model.bones[bone].parent >= 0 )
				bone = model.bones[bone].parent;
			if ( root != bone )
				Error( "vertex %d attached to 2 different roots\n", i );
		}
	}
}

/*
=============
SkelModel::NormalizeBlends
=============
*/
void SkelModel::NormalizeBlends( ModelVert *vert, int vertNum ) {
	ModelVert in;
	float totalweight, maxweight;
	int i, j, k;

	if ( vert->numbones == 0 ) {
		Error( "No valid weights on vertex %d\n", vertNum );
	}
	in = *vert;
	totalweight = 0;
	for ( i = 0; i < in.numbones; i++ ) {
		totalweight += in.blend[i].weight;
	}
#line 2540
	assert( totalweight );
	if ( totalweight != 1 ) {
		for ( i = 0; i < in.numbones; i++ ) {
			in.blend[i].weight *= 1 / totalweight;
		}
	}
	vert->numbones = 0;
	totalweight = 0;
	for ( i = 0; i < in.numbones; i++ ) {
		for ( k = i + 1; k < in.numbones; k++ ) {
			if ( in.blend[i].bone == in.blend[k].bone ) {
				in.blend[i].weight += in.blend[k].weight;
				in.numbones--;
				in.blend[k] = in.blend[in.numbones];
			}
		}
	}
	for ( ;; ) {
		maxweight = 0;
		j = -1;
		for ( k = 0; k < in.numbones; k++ ) {
			if ( in.blend[k].bone != -1 && in.blend[k].weight > maxweight ) {
				j = k;
				maxweight = in.blend[k].weight;
			}
		}
		if ( maxweight == 0 ) {
			break;
		}
#line 2583
		assert( j != -1 );
		if ( maxweight < 0.01f ) {
			LogVertex( vert, "Weight too small" );
			in.blend[j].bone = -1;
			continue;
		}
		vert->blend[vert->numbones].bone = in.blend[j].bone;
		vert->blend[vert->numbones].weight = maxweight;
		in.blend[j].bone = -1;
		totalweight += maxweight;
		vert->numbones++;
		if ( vert->numbones >= 4 ) {
			for ( k = 0; k < in.numbones; k++ ) {
				if ( in.blend[k].bone != -1 ) {
					LogVertex( vert, "Max bones exceeded" );
				}
			}
			break;
		}
	}
#line 2613
	assert( totalweight > 0 );
	assert( vert->numbones > 0 );
	if ( totalweight != 1 ) {
		for ( i = 0; i < vert->numbones; i++ ) {
			vert->blend[i].weight *= 1 / totalweight;
		}
	}
}

/*
=============
SkelModel::MakeRigid
=============
*/
void SkelModel::MakeRigid( const char *root ) {
	int bone;
	if ( !root[0] ) {
#line 2633
		assert( model.numbones > 0 );
		model.numbones = 1;
		model.bones[0].name[0] = 0;
		bone = 0;
	} else {
		for ( bone = 0; bone < model.numbones; bone++ ) {
			if ( !stricmp( model.bones[bone].name, root ) )
				break;
		}
		if ( bone == model.numbones )
			Error( "rigid root '%s' not found", root );
	}
	for ( int i = 0; i < model.numverts; i++ ) {
		ModelVert *vert = &model.verts[i];
#line 2653
		assert( vert->numbones > 0 );
		Blend &blend = vert->blend[0];
		vert->numbones = 1;
		blend.bone = bone;
		blend.weight = 1;
	}
}

/*
=============
SkelModel::ClassifyBones
=============
*/
void SkelModel::ClassifyBones( int lod ) {
	for ( int i = 0; i < model.numbones; i++ ) {
		ModelBone *bone = &model.bones[i];
		int j;
		for ( j = 0; j < numPartClassifications[lod]; j++ ) {
			if ( !stricmp( bone->name, partClassifications[lod][j].name ) )
				break;
		}
		if ( j != numPartClassifications[lod] )
			bone->classification = partClassifications[lod][j].classification;
		else if ( bone->parent != -1 )
			bone->classification = model.bones[bone->parent].classification;
		else
			bone->classification = 0;
	}
}

/*
=============
SkelModel::UpdateEdgeLengths
=============
*/
void SkelModel::UpdateEdgeLengths( ModelVert *v1, ModelVert *v2 ) {
	float length = Vec3Distance( v1->pos, v2->pos );
	if ( length > v1->maxEdgeLength )
		v1->maxEdgeLength = length;
	if ( length > v2->maxEdgeLength )
		v2->maxEdgeLength = length;
	if ( length < v1->minEdgeLength )
		v1->minEdgeLength = length;
	if ( length < v2->minEdgeLength )
		v2->minEdgeLength = length;
}

/*
=============
SkelModel::CalculateEdgeLengths
=============
*/
void SkelModel::CalculateEdgeLengths() {
	int i;
	for ( int vertIndex = 0; vertIndex < model.numSourceVerts; vertIndex++ ) {
		model.verts[vertIndex].maxEdgeLength = 0;
		model.verts[vertIndex].minEdgeLength = FLT_MAX;
	}
	ModelFace *face = model.faces;
	for ( i = 0; i < model.numfaces; i++, face++ ) {
		UpdateEdgeLengths( &model.verts[face->corners[0].index], &model.verts[face->corners[1].index] );
		UpdateEdgeLengths( &model.verts[face->corners[0].index], &model.verts[face->corners[2].index] );
		UpdateEdgeLengths( &model.verts[face->corners[1].index], &model.verts[face->corners[2].index] );
	}
}

/*
=============
SkelModel::LinkFaceVertex
=============
*/
void SkelModel::LinkFaceVertex( int faceIndex, int vertexIndex ) {
	FaceCorner *vert = &model.faces[faceIndex].corners[vertexIndex];
	if ( !model.verts[vert->index].merged )
		return;
	for ( int i = faceIndex + 1; i < model.numfaces; i++ ) {
		FaceCorner *other = model.faces[i].corners;
		for ( int j = 0; j < 3; j++, other++ ) {
			if ( other->index == vert->index ) {
				FaceCorner *link = other;
				do {
					if ( link == vert )
						return;
					link = link->next;
				} while ( link != other );
				FaceCorner *next = vert->next;
				FaceCorner *prev = other->prev;
				vert->next = other;
				other->prev = vert;
				prev->next = next;
				next->prev = prev;
				return;
			}
		}
	}
}

#line 2516
/*
=============
SkelModel::MergeDuplicateVerts
=============
*/
void SkelModel::MergeDuplicateVerts() {
	int i;

	model.numverts = 0;
	for ( i = 0; i < model.numSourceVerts; i++ ) {
		model.vertRemap[i] = FindVertex( &model.verts[i] );
		if ( model.vertRemap[i] != model.numverts ) {
			if ( model.verts[i].merged ) {
				model.verts[model.vertRemap[i]].merged = true;
			}
		} else {
#line 3068
			assert( model.numverts <= i );
			memcpy( &model.verts[model.numverts], &model.verts[i], sizeof( ModelVert ) );
			model.numverts++;
		}
	}
}

// True when every pair of normals on the ring agrees in direction.
/*
=============
NormalsAgree
=============
*/
static bool NormalsAgree( FaceCorner *head ) {
	FaceCorner *a, *b;

	a = head;
	do {
		for ( b = a->next; b != head; b = b->next ) {
			if ( Vec3Dot( a->normal, b->normal ) <= 0 ) {
				return false;
			}
		}
		a = a->next;
	} while ( a != head );
	return true;
}

/*
=============
SkelModel::CalculateBoneBounds
=============
*/
void SkelModel::CalculateBoneBounds() {
	int b, vertIndex;
	vec3_t mins, maxs;
	vec3_t delta, local;
	float inverse[3][3];
	BonePose *pose;
	ModelBone *bone;
	ModelVert *vert;

	for ( b = 0; b < model.numbones; b++ ) {
		mins[0] = 0;
		mins[1] = 0;
		mins[2] = 0;
		maxs[0] = 0;
		maxs[1] = 0;
		maxs[2] = 0;
		for ( vertIndex = 0; vertIndex < model.numverts; vertIndex++ ) {
#line 3266
			assert( model.verts[vertIndex].numbones > 0 );
			Blend *blend = model.verts[vertIndex].blend;
			if ( blend->bone == b ) {
				vert = &model.verts[vertIndex];
				pose = &model.poses->pose[blend->bone];
				delta[0] = vert->pos[0] - pose->origin[0];
				delta[1] = vert->pos[1] - pose->origin[1];
				delta[2] = vert->pos[2] - pose->origin[2];
				MatrixTranspose( pose->axis, inverse );
				MatrixTransformVector( delta, inverse, local );
				if ( local[0] < mins[0] ) {
					mins[0] = local[0];
				}
				if ( local[0] > maxs[0] ) {
					maxs[0] = local[0];
				}
				if ( local[1] < mins[1] ) {
					mins[1] = local[1];
				}
				if ( local[1] > maxs[1] ) {
					maxs[1] = local[1];
				}
				if ( local[2] < mins[2] ) {
					mins[2] = local[2];
				}
				if ( local[2] > maxs[2] ) {
					maxs[2] = local[2];
				}
			}
		}
		bone = &model.bones[b];
		bone->mins[0] = mins[0];
		bone->mins[1] = mins[1];
		bone->mins[2] = mins[2];
		bone->maxs[0] = maxs[0];
		bone->maxs[1] = maxs[1];
		bone->maxs[2] = maxs[2];
	}
}

/*
=============
SkelModel::CopyBoneBounds
=============
*/
void SkelModel::CopyBoneBounds( SkelModel *source ) {
	int i, j;
	ModelBone *bone, *sourceBone;

	for ( j = 0; j < model.numbones; j++ ) {
		bone = &model.bones[j];
		bone->mins[0] = 0;
		bone->mins[1] = 0;
		bone->mins[2] = 0;
		bone->maxs[0] = 0;
		bone->maxs[1] = 0;
		bone->maxs[2] = 0;
	}
	for ( i = 0; i < source->model.numbones; i++ ) {
		sourceBone = &source->model.bones[i];
		const char *name = sourceBone->name;
		for ( j = 0; j < model.numbones; j++ ) {
			bone = &model.bones[j];
			if ( !strcmp( name, bone->name ) ) {
				VectorCopy( sourceBone->mins, bone->mins );
				VectorCopy( sourceBone->maxs, bone->maxs );
				break;
			}
		}
	}
}

/*
=============
SkelModel::BuildVertexHash
=============
*/
void SkelModel::BuildVertexHash() {
	vec3_t mins, maxs;
	float maxEdge, edge;
	int i, j, n, x, y, z;
	ModelFace *face;
	ModelVert *vert;

	ClearBounds( mins, maxs );
	maxEdge = 0;
	for ( i = 0; i < model.numSourceVerts; i++ ) {
		AddPointToBounds( model.verts[i].pos, mins, maxs );
		edge = model.verts[i].maxEdgeLength * 0.01f;
		if ( maxEdge < edge ) {
			maxEdge = edge;
		}
	}
	maxEdge *= 1.00001f;
	for ( i = 0; i < 3; i++ ) {
		if ( maxs[i] - mins[i] <= maxEdge * 62.998f ) {
			cellSize[i] = maxEdge;
		} else {
			cellSize[i] = ( maxs[i] - mins[i] ) * ( 1.0f / 62.998f );
		}
		gridMins[i] = mins[i] - cellSize[i] * 0.501f;
		gridScale[i] = 1.0f / cellSize[i];
	}
	hashNodes = new VertexHashNode[model.numfaces * 3];
	memset( hashNodes, 0, model.numfaces * 3 * sizeof( VertexHashNode ) );
	memset( grid, 0, sizeof( grid ) );
	n = 0;
	for ( i = 0; i < model.numfaces; i++ ) {
		face = &model.faces[i];
		for ( j = 0; j < 3; j++ ) {
			vert = &model.verts[face->corners[j].index];
			x = (int)( ( vert->pos[0] - gridMins[0] ) * gridScale[0] );
			y = (int)( ( vert->pos[1] - gridMins[1] ) * gridScale[1] );
			z = (int)( ( vert->pos[2] - gridMins[2] ) * gridScale[2] );
			hashNodes[n].face = face;
			hashNodes[n].vert = vert;
			hashNodes[n].next = grid[x][y][z];
			grid[x][y][z] = &hashNodes[n];
			n++;
		}
	}
}

/*
=============
SkelModel::SkelModel
=============
*/
SkelModel::SkelModel() : errorLogFile( 0 ), errorLogName( 0 ), hashNodes( 0 ) {
	Init();
}

/*
=============
SkelModel::~SkelModel
=============
*/
inline SkelModel::~SkelModel() {
	Free();
	delete [] hashNodes;
}

/*
=============
Animation::LoadModel
=============
*/
void Animation::LoadModel( const char *filename ) {
	Script script;
	script.LoadFile( filename );
	script.MatchToken( "MODEL", true );
	script.MatchToken( "VERSION", true );
	int version = script.GetInteger( false );
	if ( version != 6 ) {
		script.Error( "Expecting version %d but found version %d.\n", 6, version );
	}
	LoadBones( script );
	LoadBasePose( script );
}

/*
=============
SkelModel::ReadVerts
=============
*/
void SkelModel::ReadVerts( Script *script ) {
	int i, j;
	ModelVert *vert;
	Blend *blend;

	script->MatchToken( "NUMVERTS", true );
	model.numSourceVerts = script->GetInteger( false );
	model.verts = new ModelVert[model.numSourceVerts];
	model.vertsSaved = new ModelVert[model.numSourceVerts];
	memset( model.verts, 0, model.numSourceVerts * sizeof( ModelVert ) );
	model.vertRemap = new int[model.numSourceVerts];
	for ( i = 0; i < model.numSourceVerts; i++ ) {
		vert = &model.verts[i];
		script->MatchToken( "VERT", true );
		if ( script->GetInteger( false ) != i ) {
			script->Error( "Vertex number out of sync" );
		}
		script->MatchToken( "OFFSET", true );
		script->GetVector( vert->pos, false );
		script->MatchToken( "BONES", true );
		vert->numbones = script->GetInteger( false );
		if ( vert->numbones >= MAX_VERT_BLENDS ) {
			Error( "Exceeded %d bones on vertex %d\n", MAX_VERT_BLENDS, i );
		}
		for ( blend = vert->blend, j = 0; j < vert->numbones; j++, blend++ ) {
			script->MatchToken( "BONE", true );
			blend->bone = script->GetInteger( false );
			if ( blend->bone < 0 || blend->bone >= model.numRootBones ) {
				script->Error( "Vertex %d has bad bone\n", j, blend->bone );
			}
			blend->bone = model.boneRemap[blend->bone];
			blend->weight = script->GetFloat( false );
			if ( blend->weight < 0 ) {
				script->Error( "Vertex %d has negative weight %.2f\n", j, blend->weight );
			}
		}
		NormalizeBlends( vert, i );
	}
}

/*
=============
SkelModel::AddSurfaceTri
=============
*/
int SkelModel::AddSurfaceTri( ModelSurface *surf, FaceCorner *corners, int object, int material, const float *tangent, const float *binormal ) {
	int numtris, numverts;
	int *index;
	int i;
	FaceCorner *corner;
	SurfTri *newTris;

	if ( IsDegenerateTriangle( corners[0].index, corners[1].index, corners[2].index ) ) {
		return -1;
	}
#line 1621
	assert( surf->numtris <= surf->maxnumtris );
	if ( surf->numtris == surf->maxnumtris ) {
		surf->maxnumtris = surf->maxnumtris ? surf->maxnumtris * 2 : 64;
		newTris = new SurfTri[surf->maxnumtris];
		if ( surf->tris ) {
			memcpy( newTris, surf->tris, surf->numtris * sizeof( SurfTri ) );
			delete[] surf->tris;
		}
		surf->tris = newTris;
	}
	numtris = surf->numtris;
	numverts = surf->numverts;
	index = surf->tris[numtris].index;
	for ( corner = corners, i = 0; i < 3; i++, corner++ ) {
		index[i] = AddSurfaceVert( surf, corner, object, material, tangent, binormal );
	}
	if ( index[0] == index[1] || index[0] == index[2] || index[1] == index[2] ) {
		surf->numverts = numverts;
		return -1;
	}
	surf->numtris++;
	return numtris;
}

#line 1284
/*
=============
SkelModel::BuildSurface
=============
*/
void SkelModel::BuildSurface( int object, int mtlId ) {
	ModelSurface surf;
	ModelSurface *current;
	ModelFace *face;
	int i, j, firstSurface, bone;

#line 1683
	assert( mtlId >= 0 );
	firstSurface = model.numsurfaces;
	current = 0;
	memset( &surf, 0, sizeof( surf ) );
	for ( i = 0, face = model.faces; i < model.numfaces; i++, face++ ) {
		if ( face->object == object && face->material == mtlId ) {
#line 1696
			assert( !face->bUsed );
			face->bUsed = true;
			face->loadIndex = AddSurfaceTri( &surf, face->corners, face->object, mtlId, face->tangent, face->binormal );
			if ( face->loadIndex < 0 ) {
				LogTriangle( face, "Degenerate triangle" );
				face->material = -1;
			}
		}
	}
	while ( surf.ResolveVertexBones() ) {
	}
	for ( i = 0, face = model.faces; i < model.numfaces; i++, face++ ) {
		if ( face->object == object && face->material == mtlId ) {
#line 1717
			assert( face->loadIndex >= 0 );
			bone = surf.verts[surf.tris[face->loadIndex].index[0]].bone;
			for ( j = firstSurface; j < model.numsurfaces; j++ ) {
				current = &model.surfaces[j];
				if ( current->boneIndex == bone ) {
					break;
				}
			}
			if ( j == model.numsurfaces ) {
				current = AddSurface( mtlId, bone );
			}
			face->loadIndex = AddSurfaceTri( current, face->corners, face->object, mtlId, face->tangent, face->binormal );
			if ( face->loadIndex >= 0 ) {
				model.unusedFaces--;
			} else {
				LogTriangle( face, "Degenerate triangle" );
				face->material = -1;
			}
		}
	}
	if ( surf.tris ) {
		delete[] surf.tris;
	}
	if ( surf.verts ) {
		delete[] surf.verts;
	}
	for ( i = firstSurface; i < model.numsurfaces; i++ ) {
		if ( current->numverts >= 5450 ) {
			Error( "Object [%s] with material [%s] has %i > %i vertices on %i triangles.\nTry separating the object into multiple objects.\n", model.objects[object], model.materials[mtlId].name, current->numverts, 5450, current->numtris );
		}
	}
}

/*
=============
SkelModel::MergeSurfaces
=============
*/
bool SkelModel::MergeSurfaces( ModelSurface *surf0, ModelSurface *surf1 ) {
	FaceCorner corners[3];
	vec3_t tangent, binormal;
	int i;

#line 1853
	assert( surf0 );
	assert( surf1 );
	assert( surf0 != surf1 );
	if ( surf0->material != surf1->material ) {
		return false;
	}
	if ( surf0->state != surf1->state ) {
		return false;
	}
	if ( ( surf0->numtris + surf1->numtris ) * 3 > 32704 ) {
		return false;
	}
	if ( surf0->numverts + surf1->numverts > 5450 ) {
		return false;
	}
	if ( surf0->boneIndex != surf1->boneIndex ) {
		if ( surf0->numtris > 100 && surf1->numtris > 100 ) {
			return false;
		}
		if ( surf0->boneIndex >= 0 && surf0->numtris > 100 ) {
			return false;
		}
		if ( surf1->boneIndex >= 0 && surf1->numtris > 100 ) {
			return false;
		}
		surf0->boneIndex = -1;
		surf1->boneIndex = -1;
	}
	for ( i = 0; i < surf1->numtris; i++ ) {
		SurfVert *v0 = &surf1->verts[surf1->tris[i].index[0]];
		SurfVert *v1 = &surf1->verts[surf1->tris[i].index[1]];
		SurfVert *v2 = &surf1->verts[surf1->tris[i].index[2]];
		SurfVertToCorner( v0, &corners[0] );
		SurfVertToCorner( v1, &corners[1] );
		SurfVertToCorner( v2, &corners[2] );
		TriangleTangents( v0->pos, v1->pos, v2->pos, v0->st, v1->st, v2->st, tangent, binormal );
		if ( AddSurfaceTri( surf0, corners, 0, surf0->material, tangent, binormal ) < 0 ) {
			model.unusedFaces++;
		}
	}
	if ( surf1->tris ) {
		delete[] surf1->tris;
		surf1->tris = 0;
	}
	if ( surf1->verts ) {
		delete[] surf1->verts;
		surf1->verts = 0;
	}
	return true;
}

/*
=============
SkelModel::SortAndMergeSurfaces
=============
*/
void SkelModel::SortAndMergeSurfaces( int first ) {
	int i, j;

	if ( model.numsurfaces - first >= 2 ) {
		qsort( &model.surfaces[first], model.numsurfaces - first, sizeof( ModelSurface ), CompareSurfaces );
		for ( i = first; i < model.numsurfaces; i++ ) {
			for ( j = i + 1; j < model.numsurfaces; ) {
				if ( MergeSurfaces( &model.surfaces[i], &model.surfaces[j] ) ) {
					model.numsurfaces--;
					model.surfaces[j] = model.surfaces[model.numsurfaces];
				} else {
					j++;
				}
			}
		}
	}
}

/*
=============
SkelModel::MarkSplitVertex
=============
*/
void SkelModel::MarkSplitVertex( int faceIndex, int cornerIndex ) {
	ModelFace *face;
	ModelVert *vert;
	VertexHashNode *node;
	float lo[3];
	int x0, y0, z0, x1, y1, z1, x, y, z;
	int object;

	face = &model.faces[faceIndex];
	vert = &model.verts[model.faces[faceIndex].corners[cornerIndex].index];
	if ( vert->merged ) {
		return;
	}
	object = face->object;

	Vec3Mad( vert->pos, -0.5f, cellSize, lo );  // Dead-code reconstruction (not original source). The grid search starts half a cell below the vertex. The map names this vector operation.
	x0 = (int)( ( lo[0] - gridMins[0] ) * gridScale[0] );
	y0 = (int)( ( lo[1] - gridMins[1] ) * gridScale[1] );
	z0 = (int)( ( lo[2] - gridMins[2] ) * gridScale[2] );
#line 2972
	assertWithInt( x0 >= 0 && x0 < 64 - 1, x0 );
	assertWithInt( y0 >= 0 && y0 < 64 - 1, y0 );
	assertWithInt( z0 >= 0 && z0 < 64 - 1, z0 );
	for ( x = x0, x1 = x0 + 1; x <= x1; x++ ) {
		for ( y = y0, y1 = y0 + 1; y <= y1; y++ ) {
			for ( z = z0, z1 = z0 + 1; z <= z1; z++ ) {
				for ( node = grid[x][y][z]; node; node = node->next ) {
					if ( node->face->object == object ) {
						continue;
					}
					const float tangentDot = Vec3Dot( face->tangent, node->face->tangent );
					if ( tangentDot < 0 ) {
						continue;
					}
					const float binormalDot = Vec3Dot( face->binormal, node->face->binormal );
					if ( binormalDot < 0 ) {
						continue;
					}
					if ( VertsMatch( node->vert, vert, 1 ) ) {
						vert->merged = true;
						node->vert->merged = true;
						return;
					}
				}
			}
		}
	}
}

/*
=============
SkelModel::SmoothNormals
=============
*/
void SkelModel::SmoothNormals() {
	int i, j, k;
	bool changed;
	int count;
	int v0, v1, v2;
	ModelFace *face, *other;
	FaceCorner *corner;

	for ( i = 0; i < model.numfaces; i++ ) {
		for ( k = 0; k < 3; k++ ) {
			MarkSplitVertex( i, k );
		}
	}
	memcpy( model.vertsSaved, model.verts, model.numSourceVerts * sizeof( ModelVert ) );
	changed = false;
	MergeDuplicateVerts();
	for ( face = model.faces, i = 0; i < model.numfaces; i++, face++ ) {
		for ( k = 0; k < 3; k++ ) {
			v0 = model.vertRemap[face->corners[k].index];
			v1 = model.vertRemap[face->corners[( k + 1 ) % 3].index];
			v2 = model.vertRemap[face->corners[( k + 2 ) % 3].index];
			if ( !model.verts[v0].merged && !model.verts[v1].merged ) {
				continue;
			}
			count = 0;
			for ( other = model.faces, j = 0; j < model.numfaces; j++, other++ ) {
				for ( int m = 0; m < 3; m++ ) {
					int w = model.vertRemap[other->corners[m].index];
					if ( ( v0 == w && v1 == model.vertRemap[other->corners[( m + 1 ) % 3].index] )
						|| ( v1 == w && v0 == model.vertRemap[other->corners[( m + 1 ) % 3].index] ) ) {
						count++;
						if ( i != j && v2 == model.vertRemap[other->corners[( m + 2 ) % 3].index] ) {
							model.verts[v0].merged = false;
							model.verts[v1].merged = false;
							changed = true;
							model.verts[v2].merged = false;
						}
					}
				}
			}
			if ( count > 2 ) {
				model.verts[v0].merged = false;
				changed = true;
				model.verts[v1].merged = false;
			}
		}
	}
	if ( changed ) {
		for ( i = 0; i < model.numSourceVerts; i++ ) {
			model.vertsSaved[i].merged = model.verts[model.vertRemap[i]].merged;
		}
		memcpy( model.verts, model.vertsSaved, model.numSourceVerts * sizeof( ModelVert ) );
		MergeDuplicateVerts();
	}
	for ( face = model.faces, i = 0; i < model.numfaces; i++, face++ ) {
		corner = face->corners;
		for ( k = 0; k < 3; k++, corner++ ) {
			corner->index = model.vertRemap[corner->index];
			corner->next = corner;
			corner->prev = corner;
		}
	}
	for ( i = 0; i < model.numfaces; i++ ) {
		for ( k = 0; k < 3; k++ ) {
			LinkFaceVertex( i, k );
		}
	}
	for ( face = model.faces, i = 0; i < model.numfaces; i++, face++ ) {
		for ( k = 0; k < 3; k++ ) {
			corner = &face->corners[k];
			if ( corner->next == corner ) {
				continue;
			}
			if ( NormalsAgree( corner ) ) {
				vec3_t sum;
				FaceCorner *c = corner;
				sum[0] = 0;
				sum[1] = 0;
				sum[2] = 0;
				do {
					sum[0] += c->normal[0];
					sum[1] += c->normal[1];
					sum[2] += c->normal[2];
					c = c->next;
				} while ( c != corner );
				Vec3Normalize( sum );
				c = corner;
				do {
					FaceCorner *next = c->next;
					c->next = c;
					c->normal[0] = sum[0];
					c->normal[1] = sum[1];
					c->normal[2] = sum[2];
					c = next;
				} while ( c != corner );
			} else {
				FaceCorner *c = corner;
				do {
					FaceCorner *next = c->next;
					c->next = c;
					c = next;
				} while ( c != corner );
			}
		}
	}
}

/*
=============
SkelModel::ReadModel
=============
*/
void SkelModel::ReadModel( Script *script ) {
	int version;

	script->MatchToken( "MODEL", true );
	script->MatchToken( "VERSION", true );
	version = script->GetInteger( false );
	if ( version != 6 ) {
		script->Error( "Expecting version %d but found version %d.\n", 6, version );
	}
	LoadBones( script );
	if ( model.numbones <= 0 ) {
		Error( "model has no bones" );
	}
	ReadBasePose( script );
	ReadVerts( script );
	ReadFaces( script );
}

/*
=============
SkelModel::LoadModel
=============
*/
void SkelModel::LoadModel( const char *filename ) {
	Script script;

	script.LoadFile( filename );
	ReadModel( &script );
}

/*
=============
SkelModel::LoadModelAndMaterials
=============
*/
void SkelModel::LoadModelAndMaterials( const char *filename, SkinOverride *overrides, int numOverrides ) {
	Script script;

	script.LoadFile( filename );
	ReadModel( &script );
	LoadObjects( &script );
	ReadMaterials( &script, overrides, numOverrides );
	CalculateFaceTangents();
}

/*
=============
SkelModel::BuildSurfaces
=============
*/
void SkelModel::BuildSurfaces() {
	int i, j, numtris, firstSurface;
	ModelSurface *surf;

	model.maxsurfaces = model.numObjects * model.numMaterials;
	model.surfaces = new ModelSurface[model.maxsurfaces];
	memset( model.surfaces, 0, model.maxsurfaces * sizeof( ModelSurface ) );
	model.unusedFaces = model.numfaces;
	model.numsurfaces = 0;
	for ( i = 0; i < model.numMaterials; i++ ) {
		firstSurface = model.numsurfaces;
		for ( j = 0; j < model.numObjects; j++ ) {
			BuildSurface( j, i );
		}
		SortAndMergeSurfaces( firstSurface );
	}
	numtris = 0;
	for ( i = 0; i < model.numsurfaces; i++ ) {
		numtris += model.surfaces[i].numtris;
	}
#line 1810
	assertMsg( model.numfaces == numtris + model.unusedFaces, va( "%i != %i + %i", model.numfaces, numtris, model.unusedFaces ) );
	delete[] model.faces;
	model.faces = 0;
	if ( model.numsurfaces > 32 ) {
		printf( "model %s has %i > %i surfaces\n", model.name, model.numsurfaces, 32 );
		for ( i = 0; i < model.numsurfaces; i++ ) {
			surf = &model.surfaces[i];
			printf( "  %s surface with material %s and %i triangles\n", surf->boneIndex < 0 ? "skinned" : "rigid", model.materials[surf->material].name, surf->numtris );
		}
		Error( "model %s has %i > %i surfaces\n", model.name, model.numsurfaces, 32 );
	}
}

/*
=============
SkelModel::BuildModel
=============
*/
void SkelModel::BuildModel( ModelLods *lods, int lod, const char *source, const char *parts, const char *sourceDir,
	bool writeOffsets, const char *surfs, const char *errorLog, const char *controllers, const char *stabilizers,
	BoneNames *bones, bool radialNormals, const float *radialOrigin, int animated, const char *rigidRoot,
	SurfaceNames *surfNames, SkinOverride *overrides, int numOverrides, bool viewmodel, const char *hitBox,
	int classificationLod ) {
	SkelModel *hitModel;
	int i;

	this->sourceDir = sourceDir;
	this->writeOffsets = writeOffsets;
	this->surfsFile = surfs;
	this->errorLogName = errorLog;
	LoadBoneControllers( controllers );
	LoadBoneStabilizers( stabilizers );
	this->viewmodel = viewmodel;
	this->radialNormals = radialNormals;
	this->radialOrigin[0] = radialOrigin[0];
	this->radialOrigin[1] = radialOrigin[1];
	this->radialOrigin[2] = radialOrigin[2];
	LoadModelAndMaterials( source, overrides, numOverrides );
	CalculateEdgeLengths();
	BuildVertexHash();
	SmoothNormals();
	if ( !animated ) {
		MakeRigid( rigidRoot );
	} else if ( rigidRoot[0] ) {
		Error( "rigid root '%s' specified without lod being forced rigid", rigidRoot );
	}
	CheckVertexRoots();
	CalculateBoneBounds();
	BuildSurfaces();
	CalculateSurfaceTangents();
	TransformNormalsToBones();
	CheckSurfaceTexCoords();
	if ( parts ) {
		ClassifyBones( classificationLod );
		if ( hitBox[0] ) {
			hitModel = new SkelModel;
			hitModel->LoadBoneControllers( controllers );
			hitModel->LoadBoneStabilizers( stabilizers );
			hitModel->LoadModel( hitBox );
			hitModel->CalculateEdgeLengths();
			hitModel->BuildVertexHash();
			hitModel->SmoothNormals();
			if ( !animated ) {
				hitModel->MakeRigid( rigidRoot );
			}
			hitModel->CheckVertexRoots();
			hitModel->CalculateBoneBounds();
			CopyBoneBounds( hitModel );
			delete hitModel;
		}
		WriteParts( parts );
	}
	ApplySkinOverrides( surfNames, overrides, numOverrides );
	WriteSurfaces( surfs );
	if ( lods->mins[0] > lods->maxs[0] ) {
		CalculateBounds( lods );
	}
	if ( lods->collisionLod == lod ) {
		FreeCollModel();
		BuildCollisionModel( &collmodel, overrides, numOverrides );
	}
	for ( i = 0; i < model.numbones; i++ ) {
		bones->parents[i] = model.bones[i].parent;
		strcpy( bones->names[i], model.bones[i].name );
	}
	bones->count = model.numbones;
	if ( errorLogFile ) {
		fclose( errorLogFile );
	}
}

