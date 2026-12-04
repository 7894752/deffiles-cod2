/*
===========================================================================
Call of Duty 2 converter plugins (2005) - source reconstruction.

Reconstructed to compile to the original binary.
===========================================================================
*/

// converters\material\image.h - image loading, compositing and saving shared by the material and light converters.

#ifndef IMAGE_H
#define IMAGE_H

#include <windows.h>
#include <stdio.h>

#include "d3dformat.h"

class ConvertValue;

// .iwi pixel formats (the GfxImageFileHeader format byte)
enum {
	IMG_FORMAT_INVALID,
	IMG_FORMAT_BITMAP_RGBA,
	IMG_FORMAT_BITMAP_RGB,
	IMG_FORMAT_BITMAP_LUMINANCE_ALPHA,
	IMG_FORMAT_BITMAP_LUMINANCE,
	IMG_FORMAT_BITMAP_ALPHA,
	IMG_FORMAT_WAVELET_RGBA,
	IMG_FORMAT_WAVELET_RGB,
	IMG_FORMAT_WAVELET_LUMINANCE_ALPHA,
	IMG_FORMAT_WAVELET_LUMINANCE,
	IMG_FORMAT_WAVELET_ALPHA,
	IMG_FORMAT_DXT1,
	IMG_FORMAT_DXT3,
	IMG_FORMAT_DXT5,
	IMG_FORMAT_DXN,
	IMG_FORMAT_COUNT
};

// sampler state bits written next to an image name
#define SAMPLER_FILTER_NEAREST		0x01
#define SAMPLER_FILTER_LINEAR		0x02
#define SAMPLER_FILTER_ANISO		0x03
#define SAMPLER_MIPMAP_NEAREST		0x04
#define SAMPLER_MIPMAP_LINEAR		0x08
#define SAMPLER_CLAMP_U				0x10
#define SAMPLER_CLAMP_V				0x20

// texture semantics: how a material uses an image (CoD2 values = the order of the material compiler's semantic name table
// "2d" .. "waterMap"; TS_WATER_MAP is named by a compile.cpp assert); Image_Save never DXT-compresses function textures
enum MaterialTextureSemantic {
	TS_2D,
	TS_FUNCTION,
	TS_COLOR_MAP,
	TS_NORMAL_MAP,
	TS_SPECULAR_MAP,
	TS_WATER_MAP
};

// GfxImage::mapType (CoD4 MapType values)
enum MapType {
	MAPTYPE_NONE,
	MAPTYPE_INVALID1,
	MAPTYPE_INVALID2,
	MAPTYPE_2D,
	MAPTYPE_3D,
	MAPTYPE_CUBE,
	MAPTYPE_COUNT
};

#define MAX_IMAGE_NAME			260
#define MAX_IMAGE_FACES			6
#define MAX_IMAGE_MIPMAPS		15
#define MAX_SOURCE_IMAGES		32

#define IWI_VERSION				5

// .iwi file header flags
#define IMG_FLAG_NOPICMIP		0x01
#define IMG_FLAG_NOMIPMAPS		0x02
#define IMG_FLAG_CUBEMAP		0x04

struct GfxImageFileHeader {
	char tag[3];
	unsigned char version;
	unsigned char format;
	unsigned char flags;
	short dimensions[3];
	int fileSizeForPicmip[4];
};

// which source bytes of a pixel are written, in file order, for a bitmap format
struct BitmapChannelMap {
	int bytesPerPixel;
	int channelCount;
	int channelOffset[4];
};

struct SourceImage {
	char name[MAX_PATH];
	FILETIME lastWriteTime;		// of the source file, for the convert cache
};

struct ImageInput {
	int version;
	int sourceImageCount;
	SourceImage sourceImages[MAX_SOURCE_IMAGES];
};

struct GfxImage;

struct ImageChannel {
	GfxImage *image;
	short chanIndex;
	unsigned char remap[256];
};

struct ImageComposite {
	int channelCount;
	int referenceChannel;
	ImageChannel channels[4];
};

struct GfxImage {
	char name[MAX_IMAGE_NAME];
	D3DFORMAT format;
	int mapType;				// MapType
	int iwiFormat;				// IMG_FORMAT_* of the .iwi written for this image
	bool isConstantColor;
	bool noPicmip;
	bool isCachedData;			// pixels come from the convert cache (Image_Save asserts !img->isCachedData)
	short width;
	short height;
	short depth;
	int channelCount;
	unsigned char *pixels[MAX_IMAGE_FACES][MAX_IMAGE_MIPMAPS];
	int mipmapCount;
	int compositeChannelCount;	// channels[] in use (0 = plain image)
	int referenceChannel;
	ImageChannel channels[4];
	ImageInput input;
};

// image_composite.cpp
void Image_AddSourceImage( const SourceImage *sourceImage, ImageInput *imageInput );
void Image_BuildComposite( ConvertValue *cv, GfxImage *image );
GfxImage *Image_CreateComposite( ConvertValue *cv, ImageComposite *composite );

// image_load.cpp
GfxImage *Image_Alloc( const char *name, int mapType, D3DFORMAT format, int width, int height );
int Image_GetMipSize( D3DFORMAT format, int width, int height );
int Image_GetFaceCount( const GfxImage *image );
void Image_Free( GfxImage *image );
void Image_LoadPixels( ConvertValue *cv, GfxImage *image );
void Image_BeginConversion( ConvertValue *cv );
void Image_WriteCacheDependencies( ConvertValue *cv );
void Image_EndConversion();
GfxImage *Image_Load( ConvertValue *cv, const char *name, int mapType, bool noPicmip, int minMipHeight, int minMipWidth );
GfxImage *Image_LoadBuiltinImage( const char *name, int mapType );
void Image_MarkAnyChanged();
void Image_MakeRelativeSourcePaths( ImageInput *input, ConvertValue *import );
GfxImage *Image_FindExisting( ConvertValue *cv, const char *name, int mapType, bool noPicmip );
const char *Image_GetSourcePath( ConvertValue *import, const char *name );
void Image_LoadDds( const char *name, unsigned char **pic, unsigned short *width, unsigned short *height, D3DFORMAT *format, bool *mipmaps );

// image_save.cpp
void Image_Save( ConvertValue *cv, const char *name, int format, GfxImage *image, unsigned char semantic );
GfxImage *Image_CompressDxt( GfxImage *srcImg, int format );

// image_save_pc.cpp
void Image_WriteBitmap( FILE *fp, GfxImageFileHeader *header, const GfxImage *img, const BitmapChannelMap *channelMap );
void Image_WriteDxt( FILE *fp, GfxImageFileHeader *header, int blockSize, GfxImage *img );
bool Image_WriteWavelet( FILE *fp, GfxImageFileHeader *header, GfxImage *img );

// image_wavelet.cpp
unsigned char *Image_CompressWavelet( GfxImage *img, int *bytesUsed );

// image_utils.cpp
unsigned char Image_SamplerStateFromStrings( const char *clamp, const char *filter );
int Image_FormatFromString( const char *name );
void Image_SetTargetDirectoryIndex( int index );
int Image_GetTargetDirectoryIndex();
const char *Image_GetNameWithoutDirPrefix( ConvertValue *cv );
void Image_GetTargetDirectory( ConvertValue *cv, int targetIndex, char *fullDir, int fullDirSize );

#endif
