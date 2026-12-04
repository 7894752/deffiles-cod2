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
#include <string.h>
#include "script.h"

#include "../shared/skelmodel_types.h"


class ConvertValue;

#define XMODEL_VERSION 20

extern "C" void SafeWrite( FILE *f, const void *buffer, int size );
extern "C" FILE *SafeOpenWrite( const char *filename );
extern "C" void Swap_Init();
extern "C" void Error( const char *fmt, ... );

extern "C" void MatrixTranspose( const float in[3][3], float out[3][3] );
extern "C" void MatrixTransformVector( const float *in, const float matrix[3][3], float *out );
extern "C" void MatrixMultiply( const float in1[3][3], const float in2[3][3], float out[3][3] );

extern ConvertValue *convertValue;

// Output byte order of the converter run (set by Convert from the target directory).
enum {
	PLATFORM_XENON,
	PLATFORM_PC
};
extern int platform;

int LittleFloatWrite_Util( float f );

extern "C" long __stdcall D3DXOptimizeFaces( const void *indices, unsigned int numFaces, unsigned int numVertices, int indices32Bit, unsigned long *faceRemap );
extern "C" long __stdcall D3DXOptimizeVertices( const void *indices, unsigned int numFaces, unsigned int numVertices, int indices32Bit, unsigned long *vertexRemap );


int GenerateTriangleStripGroups( const unsigned short *indices, unsigned short numIndices,
	triangleIndexGroup_t **groups, unsigned short *remap, int useVertexCache );
extern "C" int GenerateTriangleListGroups( const unsigned short *indices, unsigned short numIndices,
	triangleIndexGroup_t **groups, unsigned short *remap, unsigned short numVerts );


// One corner of a source face.
struct FaceCorner {
	int index; // vertex index
	vec3_t normal;
	float color[4];
	float st[2];
	FaceCorner *prev; // ring of corners sharing a vertex
	FaceCorner *next;
};

struct ModelFace {
	int object;
	int material;
	int unused;
	FaceCorner corners[3];
	vec3_t tangent;
	vec3_t binormal;
	bool bUsed;
	int loadIndex; // first triangle index in the surface, -1 when culled
};


#define TRI_VERT_RATIO 6


struct SurfVert {
	int index; // model vertex
	int bone;
	vec3_t pos;
	vec3_t normal;
	unsigned char color[4];
	float st[2];
	vec3_t tangent;
	vec3_t binormal;
};

struct ModelSurface {
	int material;
	int numtris;
	int numverts;
	int maxnumtris;
	int maxnumverts;
	int numUniqueVerts; // set when the surface is written
	int boneIndex; // -1 for a physiqued surface
	int state; // tiling state, written as a byte
	SurfTri *tris;
	SurfVert *verts;

	int ResolveVertexBones();
};


struct CollSurface {
	CollTri *tris;
	int numTris;
	int maxTris;
	vec3_t mins;
	vec3_t maxs;
	int boneIndex;
	int contents;
	int surfaceFlags;
};


struct CollModel {
	CollSurface *collSurfs;
	int numCollSurfs;
	int maxCollSurfs;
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
	char (*objects)[0x40];
	MaterialName *materials;
	int nodePart;
	BonePose *nodeFrames;
	short *animToModel;
	int *boneRemap;
	int spare;
};


#define MAX_LODS 4


#include "../shared/model_info.h"

struct ModelLods : ModelInfo {
	int collisionLod;
	unsigned char flags;
};


struct SkinOverride {
	char material[MODEL_NAME_LEN];
	char skin[MODEL_NAME_LEN];
	bool used;
};

#include "../shared/model_material.h"

extern char materialDir[256];


extern PartClassification partClassifications[2][MAX_CLASSIFICATION];
extern int numPartClassifications[2];
void FreeCollModel();


// Corner of a face in the vertex grid (FindVertex / MarkSplitVertex).
struct VertexHashNode {
	ModelFace *face;
	ModelVert *vert;
	VertexHashNode *next;
};

class SkelModel {
public:
	ModelData model;
	FILE *file;
	const char *sourceDir;
	const char *surfsFile;
	FILE *errorLogFile;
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
	VertexHashNode *hashNodes;
	VertexHashNode *grid[64][64][64];
	vec3_t gridMins;
	vec3_t gridScale;
	vec3_t cellSize;
	bool hasPhysiquedSurface;
	bool exceedsTriVertRatio;

	/*
	=============
	SkelModel::WriteVec3
	=============
	*/
	void WriteVec3( const vec3_t v ) {
		int out[3];

		out[0] = LittleFloatWrite_Util( v[0] );
		out[1] = LittleFloatWrite_Util( v[1] );
		out[2] = LittleFloatWrite_Util( v[2] );
		SafeWrite( file, out, sizeof( out ) );
	}
	void WriteColor( const unsigned char *color );
	void WriteQuat( const short *q );
	void WriteBlend( const Blend *blend, const vec3_t offset );
	void CopyFile( const char *srcFilename, const char *destFilename );
	const char *ImageLanguage( const char *filename, int *language );
	char *StripImageLanguage( const char *filename );
	void QuantizeBlendWeights( float mainWeight, const float *minorWeights, int minorWeightCount, unsigned char *mainWeightByte, unsigned short *minorWeightShorts );
	void WriteSurface( ModelSurface *surf );
	void WriteParts( const char *filename );
	void WriteSurfaces( const char *filename );
	void ApplySkinOverrides( SurfaceNames *surfNames, SkinOverride *overrides, int numOverrides );
	void WriteXModel( const char *filename, ModelLods *lods, SurfaceNames *surfNames );
	void ConvertModelLod( ConvertValue *cv, ModelLods *lods, int lod, bool writeParts, const char *controllers,
		const char *stabilizers, BoneNames *bones, bool radialNormals, const float *radialOrigin, bool writeOffsets,
		int type, const char *rigidRoot, SurfaceNames *surfNames, SkinOverride *overrides, int overrideCount, const char *hitBox );

	/*
	=============
	SkelModel::Init
	=============
	*/
	void Init() {
		memset( &model, 0, sizeof( model ) );
		numControllers = 0;
		numStabilizers = 0;
	}
	void LoadBoneControllers( const char *text );
	void LoadBoneStabilizers( const char *text );
	void LoadObjects( Script *script );
	MaterialName *FindImage( const char *name );
	bool ReadMaterialHeader( MaterialHeader *header, FILE *f );
	bool LoadMaterialHeader( const char *name, MaterialHeader *header );
	bool UsesRadialNormals( const char *material, SkinOverride *overrides, int numOverrides );
	void CalculateFaceTangents();
	void CalculateSurfaceTangents();
	bool MergeSurfaces( ModelSurface *surf0, ModelSurface *surf1 );
	void SortAndMergeSurfaces( int first );
	void LoadBones( Script *script );

	void ReadBasePose( Script *script );
	void ReadFaces( Script *script );
	bool VertsEqual( int a, int b );
	bool IsDegenerateTriangle( int i0, int i1, int i2 );
	void LogMessage( const char *message );
	void LogTriangle( ModelFace *face, const char *message );
	void LogVertex( ModelVert *vert, const char *message );
	int AddSurfaceVert( ModelSurface *surf, FaceCorner *corner, int object, int material, const float *tangent, const float *binormal );
	int AddSurfaceTri( ModelSurface *surf, FaceCorner *corners, int object, int material, const float *tangent, const float *binormal );
	ModelSurface *AddSurface( int material, int bone );
	void CalculateBounds( ModelInfo *info );
	void ParseShaderSurfaceParms( const char *shaderName, int *contentFlags, int *surfaceFlags );
	void GetMaterialContents( const char *material, int *contents, int *surfaceFlags, SkinOverride *overrides, int numOverrides );
	void AddCollisionTriangle( CollSurface *collSurf, int v0, int v1, int v2 );
	int FindCollSurface( CollModel *cm, int bone, int contents, int surfaceFlags );
	void BuildCollisionModel( CollModel *cm, SkinOverride *overrides, int numOverrides );
	void TransformNormalsToBones();
	void CheckSurfaceTexCoords();
	void CheckVertexRoots();
	void NormalizeBlends( ModelVert *vert, int vertNum );
	void MakeRigid( const char *rootName );
	void ClassifyBones( int lod );
	void BuildVertexHash();
	void BuildModel( ModelLods *lods, int lod, const char *source, const char *parts, const char *sourceDir,
		bool writeOffsets, const char *surfs, const char *errorLog, const char *controllers, const char *stabilizers,
		BoneNames *bones, bool radialNormals, const float *radialOrigin, int animated, const char *rigidRoot,
		SurfaceNames *surfNames, SkinOverride *overrides, int numOverrides, bool viewmodel, const char *hitBox,
		int classificationLod );
	void UpdateEdgeLengths( ModelVert *a, ModelVert *b );
	void CalculateEdgeLengths();

	int FindVertex( const ModelVert *vert );
	void MergeDuplicateVerts();
	void MarkSplitVertex( int faceIndex, int cornerIndex );
	void LinkFaceVertex( int faceIndex, int cornerIndex );
	void SmoothNormals();
	void CalculateBoneBounds();
	void CopyBoneBounds( SkelModel *source );
	void ReadMaterials( Script *script, SkinOverride *overrides, int numOverrides );
	void ReadVerts( Script *script );
	SkelModel();
	~SkelModel();
	void Free();
	void LoadModel( const char *filename );
	void LoadModelAndMaterials( const char *filename, SkinOverride *overrides, int numOverrides );
	void BuildSurface( int object, int mtlID );
	void BuildSurfaces();
	void ReadModel( Script *script );
};

#endif
