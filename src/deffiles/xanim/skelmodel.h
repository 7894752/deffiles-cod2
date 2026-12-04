/*
===========================================================================
Call of Duty converter plugins (2003) - source reconstruction.

Distributed under the terms in
COPYING (GPL version 3 or later, with id Software's additional terms).
===========================================================================
*/

#ifndef SKELMODEL_H
#define SKELMODEL_H

#include <stdio.h>

class Script;

#include "../shared/skelmodel_types.h"


class ConvertValue;

extern "C" void SafeWrite( FILE *f, const void *buffer, int size );
extern "C" FILE *SafeOpenWrite( const char *filename );
extern "C" void Swap_Init();
extern "C" void Error( const char *fmt, ... );

extern ConvertValue *convertValue;


int GenerateTriangleStripGroups( const unsigned short *indices, unsigned short numIndices,
	triangleIndexGroup_t **groups, unsigned short *remap, int useVertexCache );
extern "C" int GenerateTriangleListGroups( const unsigned short *indices, unsigned short numIndices,
	triangleIndexGroup_t **groups, unsigned short *remap, unsigned short numVerts );

// One corner of a source face.
struct FaceCorner {
	int index; // vertex index
	float st[2];
	vec3_t normal;
	FaceCorner *prev; // ring of corners sharing a vertex
	FaceCorner *next;
};

struct ModelFace {
	int object;
	int material;
	int unused;
	FaceCorner corners[3];
	bool bUsed;
	int loadIndex; // first triangle index in the surface, -1 when culled
};


struct SurfVert {
	int index; // model vertex
	int bone;
	float st[2];
	vec3_t normal;
};

struct ModelSurface {
	int object;
	int material;
	int numtris;
	int numverts;
	int numUniqueVerts; // set when the surface is written
	int numStrips;
	int boneIndex; // -1 for a physiqued surface
	int state; // tiling state, written as a byte
	SurfTri *tris;
	SurfVert *verts;

	int ResolveVertexBones();
};


struct CollSurface {
	CollTri tris[MAX_TRIANGLES];
	int numCollTris;
	vec3_t mins;
	vec3_t maxs;
	int boneIdx;
	int contents;
	int surfaceFlags;
};


struct CollModel {
	CollSurface collSurfs[MAX_COLL_SURFS];
	int numCollSurfs;
};


// Working model data.
struct ModelData {
	char name[64];
	int framerate;
	int numverts;
	int numSourceVerts;
	int numfaces;
	int numParts;
	int numNodeParts;
	int numbones;
	int numRootBones;
	int numframes;
	int numsurfaces;
	int maxsurfaces;
	int numObjects;
	int numMaterials;
	int unusedFaces;
	int *vertRemap;
	ModelVert *verts;
	ModelVert *vertsSaved;
	ModelFace *faces;
	BonePoses *poses;
	ModelBone *bones;
	ModelSurface *surfaces;
	char (*objectNames)[0x40];
	MaterialName *materialNames;
	int nodePart;
	BonePose *nodeFrames;
	short *animToModel;
	int *boneRemap;
};

#define MAX_LODS 3

#include "../shared/model_info.h"

struct ModelLods : ModelInfo {
	int collisionLod;
};


struct SkinOverride {
	char material[MODEL_NAME_LEN];
	char object[MODEL_NAME_LEN];
	char skin[MODEL_NAME_LEN];
	bool used;
};


void WriteXModel( const char *filename, ModelLods *lods, SurfaceNames *surfNames );


extern PartClassification partClassifications[MAX_CLASSIFICATION];
extern int numPartClassifications;

class SkelModel {
public:
	ModelData model;
	FILE *file;
	const char *sourceDir;
	const char *targetRoot;
	const char *skinDir;
	const char *surfsFile;
	FILE *errorLogFile;  // Dead-code reconstruction (not original source). The later model logger owns its stream and path. The June converter retains no separate logger globals.
	const char *errorLogName;
	vec3_t radialOrigin;
	bool radialNormals;
	bool writeOffsets;
	bool viewmodel;
	float rotationThreshold;
	float translationThreshold;
	int numControllers;
	char controllerNames[MAX_BONE_CONTROLLERS][MODEL_NAME_LEN]; // bone that gets a controller
	char controllerTargets[MAX_BONE_CONTROLLERS][MODEL_NAME_LEN]; // controller bone to add
	int controllerUsed[MAX_BONE_CONTROLLERS];
	int numStabilizers;
	char stabilizerNames[MAX_BONE_STABILIZERS][MODEL_NAME_LEN];
	char stabilizerTargets[MAX_BONE_STABILIZERS][MODEL_NAME_LEN];
	int stabilizerUsed[MAX_BONE_STABILIZERS];

	void WriteColor( const unsigned char *color );
	void WriteVec3( const vec3_t v );
	void WriteQuat( const short *q );
	void WriteBlend( const Blend *blend, bool noWeight, const vec3_t offset );
	void CopyFile( const char *srcFilename, const char *destFilename );
	const char *ImageLanguage( const char *filename, int *language );
	char *StripImageLanguage( const char *filename );
	void CopySurfaceImage( ModelSurface *surf );
	void WriteSurface( ModelSurface *surf );
	void WriteParts( const char *filename );
	MaterialName *FindOrAddImage( const char *name );
	void WriteSurfaces( const char *filename );
	void ApplySkinOverrides( SurfaceNames *surfNames, SkinOverride *overrides, int numOverrides );

	void Init();
	void LoadBoneControllers( const char *text );
	void LoadBoneStabilizers( const char *text );
	void LoadObjects( Script *script );
	void LogMessage( const char *message );
	MaterialName *FindImage( const char *name );
	void LoadBones( Script *script );

	void ReadBasePose( Script *script );
	void ReadFaces( Script *script );
	bool VertsEqual( int a, int b );
	int AddSurfaceVert( ModelSurface *surf, FaceCorner *corner, int object, int material );
	int AddSurfaceTri( ModelSurface *surf, FaceCorner *corners, int object, int material );
	ModelSurface *AddSurface( int object, int material, int bone );
	void CalculateBounds( ModelInfo *info );
	void ParseShaderSurfaceParms( const char *shaderName, int *contentFlags, int *surfaceFlags );
	void BuildCollisionModel( CollModel &collmodel );
	void TransformNormalsToBones();
	void CheckSurfaceTexCoords();
	void CheckVertexRoots();
	void NormalizeBlends( ModelVert *vert, int vertNum );
	void MakeRigid( const char *rootName );
	void ClassifyBones();
	void UpdateEdgeLengths( ModelVert *a, ModelVert *b );
	void CalculateEdgeLengths();

	int FindVertex( const ModelVert *vert );
	void MergeDuplicateVerts();
	void MarkSplitVertex( int faceIndex, int cornerIndex );
	void LinkFaceVertex( int faceIndex, int cornerIndex );
	void SmoothNormals();
	void CalculateBoneBounds();
	void CopyBoneBounds( SkelModel *source );
	bool UsesRadialNormals( const char *material );
	void ReadMaterials( Script *script, int numExtra );
	void ReadVerts( Script *script );
	SkelModel();
	~SkelModel();
	void Free();
	void LoadModel( const char *filename );
	void LoadModelAndMaterials( const char *filename, int numExtra );
	void BuildSurface( int object, int mtlID );
	void BuildSurfaces();
	void ReadModel( Script *script );
	void ReadModelAndMaterials( Script *script, int numExtra );
};

#endif
