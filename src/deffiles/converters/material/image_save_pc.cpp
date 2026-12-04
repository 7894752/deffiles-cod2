#include <windows.h>
#include <stdio.h>

#include "../../shared/assertive.h"
#include "utils.h"
#include "image.h"

#include <dxtlib/dxtlib.h>

/*
=============
Image_ShrinkForPicmip
=============
*/
static inline void Image_ShrinkForPicmip( GfxImageFileHeader *header, int picmip )
{
	int dimension;

	for ( dimension = 0; dimension < ARRAY_COUNT( header->dimensions ); dimension++ )
		header->dimensions[dimension] = ((header->dimensions[dimension] - 1) >> picmip) + 1;
}

/*
=============
Image_GetPicmip
=============
*/
static inline int Image_GetPicmip( const GfxImageFileHeader *header, const GfxImage *img )
{
	if ( header->flags & (IMG_FLAG_NOPICMIP | IMG_FLAG_NOMIPMAPS) )
		return 0;
	if ( img->width <= 16 && img->height <= 16 && img->depth <= 16 )
		return 0;
	return min( 0, img->mipmapCount - 1 );
}

/*
=============
Image_WriteBitmap
=============
*/
void Image_WriteBitmap( FILE *fp, GfxImageFileHeader *header, const GfxImage *img, const BitmapChannelMap *channelMap )
{
	int picmip;
	int faceCount;
	int mipLevel;
	int width;
	int height;
	int depth;
	int face;
	const unsigned char *pixels;
	int pixelIndex;
	int chanIndex;
	unsigned int picmipIndex;

	picmip = Image_GetPicmip( header, img );
	Image_ShrinkForPicmip( header, picmip );
	faceCount = Image_GetFaceCount( img );
	fwrite( header, sizeof( *header ), 1, fp );
	for ( mipLevel = img->mipmapCount - 1; mipLevel >= picmip; mipLevel-- )
	{
		width = max( 1, img->width >> mipLevel );
		height = max( 1, img->height >> mipLevel );
		depth = max( 1, img->depth >> mipLevel );
		for ( face = 0; face < faceCount; face++ )
		{
			pixels = img->pixels[face][mipLevel];
			for ( pixelIndex = 0; pixelIndex < width * height * depth; pixelIndex++ )
			{
				for ( chanIndex = 0; chanIndex < channelMap->channelCount; chanIndex++ )
					fputc( pixels[channelMap->channelOffset[chanIndex]], fp );
				pixels += channelMap->bytesPerPixel;
			}
		}
		if ( mipLevel - picmip < ARRAY_COUNT( header->fileSizeForPicmip ) )
			header->fileSizeForPicmip[mipLevel - picmip] = ftell( fp );
	}
	for ( picmipIndex = img->mipmapCount - picmip; picmipIndex < ARRAY_COUNT( header->fileSizeForPicmip ); picmipIndex++ )
		header->fileSizeForPicmip[picmipIndex] = header->fileSizeForPicmip[img->mipmapCount - picmip - 1];

	fseek( fp, 0, SEEK_SET );
	fwrite( header, sizeof( *header ), 1, fp );
}

/*
=============
Image_WriteDxt
=============
*/
void Image_WriteDxt( FILE *fp, GfxImageFileHeader *header, int blockSize, GfxImage *img )
{
	GfxImage *dxtImg;
	int picmip;
	int faceCount;
	int mipLevel;
	int width;
	int height;
	int mipSize;
	int face;
	unsigned int picmipIndex;

	if ( img->format == D3DFMT_A8R8G8B8 )
		dxtImg = Image_CompressDxt( img, header->format );
	else
		dxtImg = img;

	picmip = Image_GetPicmip( header, img );
	Image_ShrinkForPicmip( header, picmip );
	faceCount = Image_GetFaceCount( img );
	fwrite( header, sizeof( *header ), 1, fp );
	for ( mipLevel = dxtImg->mipmapCount - 1; mipLevel >= picmip; mipLevel-- )
	{
		width = max( 1, dxtImg->width >> mipLevel );
		height = max( 1, dxtImg->height >> mipLevel );
		mipSize = ((height + 3) >> 2) * ((width + 3) >> 2) * blockSize;
		for ( face = 0; face < faceCount; face++ )
			fwrite( dxtImg->pixels[face][mipLevel], 1, mipSize, fp );
		if ( mipLevel - picmip < ARRAY_COUNT( header->fileSizeForPicmip ) )
			header->fileSizeForPicmip[mipLevel - picmip] = ftell( fp );
	}
	for ( picmipIndex = dxtImg->mipmapCount - picmip; picmipIndex < ARRAY_COUNT( header->fileSizeForPicmip ); picmipIndex++ )
		header->fileSizeForPicmip[picmipIndex] = header->fileSizeForPicmip[dxtImg->mipmapCount - picmip - 1];

	fseek( fp, 0, SEEK_SET );
	fwrite( header, sizeof( *header ), 1, fp );
	fclose( fp );

	if ( dxtImg != img )
		Image_Free( dxtImg );
}

/*
=============
Image_WriteWavelet
=============
*/
#line 260
bool Image_WriteWavelet( FILE *fp, GfxImageFileHeader *header, GfxImage *img )
{
	int picmip;
	unsigned char *data;
	int bytesUsed[MAX_IMAGE_MIPMAPS + 1];
	int faceCount;
	int uncompressedSize;
	int compressedSize;
	unsigned int picmipIndex;
	bool written;

	if ( img->mipmapCount == 1 )
		return false;
	if ( header->format == IMG_FORMAT_DXT1 || header->format == IMG_FORMAT_DXT3 || header->format == IMG_FORMAT_DXT5 )
		return false;
	if ( (img->width & (img->width - 1)) || !IsPower2( img->height ) || (img->depth & (img->depth - 1)) )
		return false;

	picmip = Image_GetPicmip( header, img );
	Image_ShrinkForPicmip( header, picmip );
	data = Image_CompressWavelet( img, bytesUsed );
	compressedSize = bytesUsed[0];

	faceCount = Image_GetFaceCount( img );
#line 287
	sanityCheck( faceCount >= 1 );
	uncompressedSize = img->width * img->channelCount * img->height * 4 / 3 * faceCount;
	written = uncompressedSize - compressedSize > 0x10000 && compressedSize < uncompressedSize * 0.9f;
	if ( written )
	{
		header->format += IMG_FORMAT_WAVELET_RGBA - IMG_FORMAT_BITMAP_RGBA;
		for ( picmipIndex = 0; picmipIndex < ARRAY_COUNT( header->fileSizeForPicmip ); picmipIndex++ )
			header->fileSizeForPicmip[picmipIndex] = bytesUsed[picmip + picmipIndex] + sizeof( *header );
		for ( picmipIndex = img->mipmapCount - picmip; picmipIndex < ARRAY_COUNT( header->fileSizeForPicmip ); picmipIndex++ )
			header->fileSizeForPicmip[picmipIndex] = header->fileSizeForPicmip[img->mipmapCount - picmip - 1];

		fseek( fp, 0, SEEK_SET );
		fwrite( header, sizeof( *header ), 1, fp );
		fwrite( data, 1, bytesUsed[0], fp );
	}

	delete data;
	return written;
}
