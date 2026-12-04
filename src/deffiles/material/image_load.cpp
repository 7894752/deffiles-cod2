#include <windows.h>
#include <ddraw.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <math.h>

#include "../shared/assertive.h"
#include "utils.h"
#include "q_round.h"
#include "../converters/material/image.h"
#include "../converters/material/filebuffer.h"
#include "convert_value.h"

#define XMD_H		// windows.h already defines INT16/INT32
extern "C" {
#include "../../libs/jpeg6b_cod2/jpeglib.h"
}

extern "C" int alwaysfails;

#define M_PI					3.14159265358979323846f

#include "image_load.h"


static ImageLoadGlobals imgLoadGlob;

static void Image_LoadFromFile( ConvertValue *import, const char *name, unsigned char **pic, unsigned short *width, unsigned short *height, D3DFORMAT *format, bool *mipmaps );

/*
=============
Image_AddSourceImageFile
=============
*/
#line 63
static void Image_AddSourceImageFile( ImageInput *imageInput, ConvertValue *import, const char *srcImagePath )
{
	SourceImage *sourceImage;
	WIN32_FIND_DATA findData;
	HANDLE findHandle;

	assert( imageInput );
	assert( srcImagePath );
	assert( imageInput->sourceImageCount < ARRAY_COUNT( imageInput->sourceImages ) );

	sourceImage = &imageInput->sourceImages[imageInput->sourceImageCount];
	memset( sourceImage, 0, sizeof( *sourceImage ) );
	imageInput->sourceImageCount++;

	strcpy( sourceImage->name, srcImagePath );
	strlwr( sourceImage->name );

	findHandle = FindFirstFile( Image_GetSourcePath( import, srcImagePath ), &findData );
	if ( findHandle != INVALID_HANDLE_VALUE )
	{
		FindClose( findHandle );
		sourceImage->lastWriteTime = findData.ftLastWriteTime;
	}
}

/*
=============
Image_Alloc
=============
*/
GfxImage *Image_Alloc( const char *name, int mapType, D3DFORMAT format, int width, int height )
{
	GfxImage *image;

	if ( strlen( name ) >= MAX_IMAGE_NAME )
		throw va( "\"%s\" is longer than %i", name, MAX_IMAGE_NAME - 1 );
	if ( imgLoadGlob.loadedImageCount == MAX_LOADED_IMAGES )
		throw va( "more than %i images used (possibly including converter internal images)", MAX_LOADED_IMAGES );

	image = new GfxImage;
	if ( !image )
		throw va( "Out of memory; image allocation failed" );
	imgLoadGlob.loadedImages[imgLoadGlob.loadedImageCount++] = image;

	strcpy( image->name, name );
	image->format = format;
	image->mapType = mapType;
	image->iwiFormat = 0;
	image->isConstantColor = false;
	image->noPicmip = true;
	image->isCachedData = false;
	image->width = width;
	image->height = height;
	image->depth = 1;
	if ( format == D3DFMT_A8 || format == D3DFMT_L8 )
		image->channelCount = 1;
	else if ( format == D3DFMT_A8L8 )
		image->channelCount = 2;
	else
		image->channelCount = format == D3DFMT_X8R8G8B8 ? 3 : 4;
	memset( image->pixels, 0, sizeof( image->pixels ) );
	image->mipmapCount = 0;
	image->compositeChannelCount = 0;
	image->input.sourceImageCount = 0;
	image->input.version = IMAGE_INPUT_VERSION;
	return image;
}

/*
=============
Image_Free
=============
*/
#line 142
void Image_Free( GfxImage *image )
{
	int faceCount;
	int faceIndex;

	assert( imgLoadGlob.loadedImageCount > 0 );
	imgLoadGlob.loadedImageCount--;
	assert( imgLoadGlob.loadedImages[imgLoadGlob.loadedImageCount] == image );

	faceCount = Image_GetFaceCount( image );
	while ( image->mipmapCount )
	{
		image->mipmapCount--;
		for ( faceIndex = 0; faceIndex < faceCount; faceIndex++ )
			delete[] image->pixels[faceIndex][image->mipmapCount];
	}
	delete image;
}

/*
=============
Image_EndConversion
=============
*/
void Image_EndConversion()
{
	while ( imgLoadGlob.loadedImageCount )
		Image_Free( imgLoadGlob.loadedImages[imgLoadGlob.loadedImageCount - 1] );
}

/*
=============
Image_SourceFileChanged
=============
*/
#line 171
static bool Image_SourceFileChanged( const SourceImage *source, ConvertValue *import )
{
	WIN32_FIND_DATA findData;
	HANDLE findHandle;

	assert( source );

	if ( strchr( source->name, '#' ) )
		return true;

	findHandle = FindFirstFile( Image_GetSourcePath( import, source->name ), &findData );
	if ( findHandle == INVALID_HANDLE_VALUE )
		return true;
	FindClose( findHandle );

	if ( CompareFileTime( &findData.ftLastWriteTime, &source->lastWriteTime ) > 0 )
		return true;
	return false;
}

/*
=============
Image_IsSourceFileChanged
=============
*/
#line 193
static bool Image_IsSourceFileChanged( const SourceImage *source, ConvertValue *import )
{
	int fileIndex;

	for ( fileIndex = 0; fileIndex < imgLoadGlob.knownFileCount; fileIndex++ )
	{
		if ( !stricmp( source->name, imgLoadGlob.knownFiles[fileIndex] ) )
			return imgLoadGlob.knownFileChanged[fileIndex];
	}

	if ( fileIndex == ARRAY_COUNT( imgLoadGlob.knownFiles ) )
		throw va( "more than %i files referenced by material", fileIndex );

	sanityCheck( fileIndex == imgLoadGlob.knownFileCount );
	imgLoadGlob.knownFileCount++;
	strcpy( imgLoadGlob.knownFiles[fileIndex], source->name );
	imgLoadGlob.knownFileChanged[fileIndex] = Image_SourceFileChanged( source, import );
	return imgLoadGlob.knownFileChanged[fileIndex];
}

/*
=============
Image_ValidateCachedImage
=============
*/
#line 217
static void Image_ValidateCachedImage( ConvertValue *import, CachedImage *cachedImage )
{
	int chanIndex;
	int cacheIndex;
	int sourceIndex;

	assert( cachedImage );
	assert( cachedImage->loaded == NULL );
	assert( !cachedImage->isValidated );

	cachedImage->isValidated = true;

	if ( cachedImage->image.compositeChannelCount )
	{
		for ( chanIndex = 0; chanIndex < cachedImage->image.compositeChannelCount; chanIndex++ )
		{
			cacheIndex = (CachedImage *)cachedImage->image.channels[chanIndex].image - imgLoadGlob.cachedImages;

			assertMsg( cacheIndex >= 0 && cacheIndex < imgLoadGlob.cachedImageCount, va( "%i not in [0, %i)", cacheIndex, imgLoadGlob.cachedImageCount ) );
			if ( !imgLoadGlob.cachedImages[cacheIndex].isValidated )
				Image_ValidateCachedImage( import, &imgLoadGlob.cachedImages[cacheIndex] );
			if ( !imgLoadGlob.cachedImages[cacheIndex].loaded )
				return;
		}
	}
	else
	{
		if ( !import && cachedImage->image.input.sourceImageCount )
			return;

		for ( sourceIndex = 0; sourceIndex < cachedImage->image.input.sourceImageCount; sourceIndex++ )
		{
			if ( Image_IsSourceFileChanged( &cachedImage->image.input.sourceImages[sourceIndex], import ) )
				return;
			import->AddSourceFile( Image_GetSourcePath( import, cachedImage->image.input.sourceImages[sourceIndex].name ) );
		}
	}

	cachedImage->loaded = Image_Alloc( cachedImage->image.name, cachedImage->image.mapType, cachedImage->image.format, cachedImage->image.width, cachedImage->image.height );

#line 258
	assert( cachedImage->loaded );
	memcpy( cachedImage->loaded, &cachedImage->image, sizeof( GfxImage ) );
	cachedImage->loaded->isCachedData = true;

	sanityCheckMsg( cachedImage->loaded->pixels[0][0] == NULL, cachedImage->image.name );
}

/*
=============
Image_FindExisting
=============
*/
GfxImage *Image_FindExisting( ConvertValue *import, const char *name, int mapType, bool noPicmip )
{
	int imageIndex;
	GfxImage *image;
	int cacheIndex;
	CachedImage *cachedImage;

	for ( imageIndex = 0; imageIndex < imgLoadGlob.loadedImageCount; imageIndex++ )
	{
		image = imgLoadGlob.loadedImages[imageIndex];
		if ( !stricmp( name, image->name ) )
		{
			if ( image->mapType != mapType )
				throw va( "ERROR: image '%s' cannot be used in a cube map and in a normal texture", name );
			return image;
		}
	}

	for ( cacheIndex = 0; cacheIndex < imgLoadGlob.cachedImageCount; cacheIndex++ )
	{
		cachedImage = &imgLoadGlob.cachedImages[cacheIndex];
		if ( !stricmp( name, cachedImage->image.name ) )
		{
			if ( cachedImage->image.mapType != mapType || cachedImage->image.noPicmip != noPicmip )
				return NULL;
			if ( !cachedImage->isValidated )
				Image_ValidateCachedImage( import, cachedImage );
			return cachedImage->loaded;
		}
	}

	return NULL;
}

/*
=============
Image_GetMipSize
=============
*/
#line 314
int Image_GetMipSize( D3DFORMAT format, int width, int height )
{
	switch ( format )
	{
	case D3DFMT_A8R8G8B8:
		return width * height * 4;
	case D3DFMT_X8R8G8B8:
		return width * height * 3;
	case D3DFMT_A8L8:
		return width * height * 2;
	case D3DFMT_A8:
	case D3DFMT_L8:
		return width * height;
	case D3DFMT_DXT1:
		return ((width + 3) >> 2) * ((height + 3) >> 2) * 8;
	case D3DFMT_DXT3:
	case D3DFMT_DXT5:
		return ((width + 3) >> 2) * ((height + 3) >> 2) * 16;
	default:
		sanityCheckFail( "unhandled case" );
		return 0;
	}
}

/*
=============
Image_MipMapL8
=============
*/
#line 343
static void Image_MipMapL8( unsigned char *in, int width, int height )
{
	int i, j;
	unsigned char *out;
	int row;
	int pixelSkip;

	assert( width > 1 || height > 1 );

	row = width;
	out = in;
	pixelSkip = width & 1;
	width >>= 1;
	height >>= 1;

	if ( width == 0 || height == 0 )
	{
		width += height;	// get largest
		for ( i = 0; i < width; i++, out++, in += 2 )
			out[0] = ( in[0] + in[1] ) >> 1;
		return;
	}

	for ( i = 0; i < height; i++, in += row + pixelSkip )
	{
		for ( j = 0; j < width; j++, out++, in += 2 )
			out[0] = ( in[0] + in[1] + in[row + 0] + in[row + 1] + 2 ) >> 2;
	}
}

/*
=============
Image_MipMapA8R8G8B8
=============
*/
#line 379
static void Image_MipMapA8R8G8B8( unsigned char *in, int width, int height )
{
	int i, j;
	unsigned char *out;
	int row;
	int pixelSkip;

	assert( width > 1 || height > 1 );

	row = width * 4;
	out = in;
	pixelSkip = ( width & 1 ) * 4;
	width >>= 1;
	height >>= 1;

	if ( width == 0 || height == 0 )
	{
		width += height;	// get largest
		for ( i = 0; i < width; i++, out += 4, in += 8 )
		{
			out[0] = ( in[0] + in[4] + 1 ) >> 1;
			out[1] = ( in[1] + in[5] + 1 ) >> 1;
			out[2] = ( in[2] + in[6] + 1 ) >> 1;
			out[3] = ( in[3] + in[7] + 1 ) >> 1;
		}
		return;
	}

	for ( i = 0; i < height; i++, in += row )
	{
		for ( j = 0; j < width; j++, out += 4, in += 8 + pixelSkip )
		{
			out[0] = ( in[0] + in[4] + in[row + 0] + in[row + 4] + 2 ) >> 2;
			out[1] = ( in[1] + in[5] + in[row + 1] + in[row + 5] + 2 ) >> 2;
			out[2] = ( in[2] + in[6] + in[row + 2] + in[row + 6] + 2 ) >> 2;
			out[3] = ( in[3] + in[7] + in[row + 3] + in[row + 7] + 2 ) >> 2;
		}
	}
}

/*
=============
Image_MipMapQ8W8V8U8
=============
*/
#line 422
static void Image_MipMapQ8W8V8U8( char *in, int width, int height )
{
	int i, j;
	char *out;
	int row;
	int pixelSkip;

	assert( width > 1 || height > 1 );

	row = width * 4;
	out = in;
	pixelSkip = ( width & 1 ) * 4;
	width >>= 1;
	height >>= 1;

	if ( width == 0 || height == 0 )
	{
		width += height;	// get largest
		for ( i = 0; i < width; i++, out += 4, in += 8 )
		{
			out[0] = ( in[0] + in[4] ) >> 1;
			out[1] = ( in[1] + in[5] ) >> 1;
			out[2] = ( in[2] + in[6] ) >> 1;
			out[3] = ( in[3] + in[7] ) >> 1;
		}
		return;
	}

	for ( i = 0; i < height; i++, in += row )
	{
		for ( j = 0; j < width; j++, out += 4, in += 8 + pixelSkip )
		{
			out[0] = ( in[0] + in[4] + in[row + 0] + in[row + 4] + 1 ) >> 2;
			out[1] = ( in[1] + in[5] + in[row + 1] + in[row + 5] + 1 ) >> 2;
			out[2] = ( in[2] + in[6] + in[row + 2] + in[row + 6] + 1 ) >> 2;
			out[3] = ( in[3] + in[7] + in[row + 3] + in[row + 7] + 1 ) >> 2;
		}
	}
}

/*
=============
Image_LoadCustomMipMap
=============
*/
#line 464
static unsigned char *Image_LoadCustomMipMap( ConvertValue *import, char *name, char *mipIndex, unsigned char *pic, int width, int height, D3DFORMAT format )
{
	char *end;
	int mipLevel;
	char suffix[MAX_PATH];
	unsigned char *mipPic;
	unsigned short mipWidth;
	unsigned short mipHeight;
	D3DFORMAT mipFormat;
	bool mipmaps;

	assert( import );
	assert( format == D3DFMT_A8R8G8B8 || format == D3DFMT_Q8W8V8U8 );

	for ( end = mipIndex + 1; isdigit( *end ); end++ )
		;
	strcpy( suffix, end );
	*end = 0;
	mipLevel = atoi( mipIndex + 1 ) + 1;
	sprintf( mipIndex + 1, "%i%s", mipLevel, suffix );

	try
	{
		Image_LoadFromFile( import, name, &mipPic, &mipWidth, &mipHeight, &mipFormat, &mipmaps );
	}
	catch ( const char * )
	{
		Image_MipMapA8R8G8B8( pic, width, height );
		return pic;
	}
	catch ( ... )
	{
		throw;
	}

	if ( mipWidth != ( width + 1 ) >> 1 || mipHeight != ( height + 1 ) >> 1 )
		throw va( "custom mipmap image '%s' should be %i x %i instead of %i x %i\n", name, ( width + 1 ) >> 1, ( height + 1 ) >> 1, mipWidth, mipHeight );
	if ( mipFormat != format )
		throw va( "custom mipmap image '%s' cannot have a different format than the base image\n", name );

	memcpy( pic, mipPic, mipWidth * mipHeight * 4 );
	return pic;
}

/*
=============
Image_GenerateMipMap
=============
*/
#line 511
static unsigned char *Image_GenerateMipMap( ConvertValue *import, char *name, D3DFORMAT format, unsigned char *pic, int width, int height )
{
	char *mipIndex;

	assert( width > 1 || height > 1 );

	switch ( format )
	{
	case D3DFMT_A8R8G8B8:
		// "name#<n>" images can bring a hand made image for every mip level
		mipIndex = strchr( name, '#' );
		if ( mipIndex )
			return Image_LoadCustomMipMap( import, name, mipIndex, pic, width, height, D3DFMT_A8R8G8B8 );
		Image_MipMapA8R8G8B8( pic, width, height );
		return pic;

	case D3DFMT_L8:
		Image_MipMapL8( pic, width, height );
		return pic;

	case D3DFMT_Q8W8V8U8:
		// signed bump map components
		Image_MipMapQ8W8V8U8( (char *)pic, width, height );
		return pic;

	case D3DFMT_DXT1:
	case D3DFMT_DXT3:
	case D3DFMT_DXT5:
		// compressed images carry their own mipmaps; step over this level
		return pic + Image_GetMipSize( format, width, height );

	default:
		sanityCheckFail( "unhandled case" );
		return pic;
	}
}

/*
=============
Image_SetPixels
=============
*/
#line 551
static void Image_SetPixels( ConvertValue *import, GfxImage *image, unsigned char *pic, int face, D3DFORMAT format, bool mipmaps, int minMipHeight, int minMipWidth )
{
	char name[MAX_IMAGE_NAME];
	int width;
	int height;
	int mipLevel;
	int mipSize;

	assert( image );
	assert( image->width > 0 );
	assert( image->height > 0 );
	assert( face >= 0 && face < ARRAY_COUNT( image->pixels ) );

	strcpy( name, image->name );
	width = image->width;
	height = image->height;
	mipLevel = 0;
	for ( ;; )
	{
		mipSize = Image_GetMipSize( image->format, width, height );
		image->pixels[face][mipLevel] = new unsigned char[mipSize];
		if ( !image->pixels[face][mipLevel] )
			throw va( "Out of memory; can't allocate %i bytes for a mipmap", mipSize );
		memcpy( image->pixels[face][mipLevel], pic, mipSize );
		mipLevel++;

		if ( !mipmaps )
			break;
		if ( width == 1 && height == 1 )
			break;
		if ( width < minMipWidth || height < minMipHeight )
			break;

		pic = Image_GenerateMipMap( import, name, format, pic, width, height );
		if ( !pic )
			break;

		width = max( 1, width >> 1 );
		height = max( 1, height >> 1 );
	}
	assert( mipLevel >= 1 && mipLevel < ARRAY_COUNT( image->pixels[face] ) );
	image->mipmapCount = mipLevel;
}

/*
=============
Image_LoadDds
=============
*/
#line 611
static void Image_LoadDds( const char *name, unsigned char **pic, unsigned short *width, unsigned short *height, D3DFORMAT *format, bool *mipmaps )
{
	char *buffer;
	int len;
	const DDSURFACEDESC2 *ddsd;
	int dataSize;
	const unsigned char *data;

#line 618
	assert( name );
	assert( pic );
	assert( width );
	assert( height );
	assert( format );
	assert( mipmaps );

	len = LoadRawFile( name, &buffer );
	if ( len <= (int)( sizeof( DWORD ) + sizeof( DDSURFACEDESC2 ) ) )
		throw va( "image '%s' is bad or missing\n", name );
	data = (const unsigned char *)buffer;
	if ( *(DWORD *)data != MAKEFOURCC( 'D', 'D', 'S', ' ' ) )
		throw va( "image '%s' is not a DDS\n", name );

	ddsd = (const DDSURFACEDESC2 *)( data + sizeof( DWORD ) );
	switch ( ddsd->ddpfPixelFormat.dwFourCC )
	{
	case D3DFMT_DXT1:
		*format = D3DFMT_DXT1;
		break;
	case D3DFMT_DXT3:
		*format = D3DFMT_DXT3;
		break;
	case D3DFMT_DXT5:
		*format = D3DFMT_DXT5;
		break;
	default:
		throw va( "image '%s' is unknown format %08x\n", name, ddsd->ddpfPixelFormat.dwFourCC );
	}

	if ( ddsd->dwSize != sizeof( DDSURFACEDESC2 ) )
		throw va( "image '%s' has bad size %i, it is probably corrupted.\n", name, ddsd->dwSize );

	*mipmaps = false;
	if ( ddsd->dwMipMapCount != 0 && ddsd->dwMipMapCount != 1 )
	{
		if ( ( 1 << ddsd->dwMipMapCount ) != 2 * max( ddsd->dwWidth, ddsd->dwHeight ) )
			throw va( "image '%s' does not have the correct number of mipmaps", name );
		*mipmaps = true;
	}

	if ( ddsd->dwWidth > MAX_DDS_SIZE || ddsd->dwHeight > MAX_DDS_SIZE )
		throw va( "image '%s' is greater than %i on one or more axes", name, MAX_DDS_SIZE );

	*width = (unsigned short)ddsd->dwWidth;
	*height = (unsigned short)ddsd->dwHeight;

	dataSize = len - ( sizeof( DWORD ) + sizeof( DDSURFACEDESC2 ) );
	*pic = new unsigned char[dataSize];
	if ( !*pic )
		throw va( "Couldn't allocate %i bytes to load image %s", dataSize, name );
	memcpy( *pic, data + sizeof( DWORD ) + sizeof( DDSURFACEDESC2 ), dataSize );

	delete[] buffer;
}

/*
=============
Image_LoadTga
=============
*/
#line 728
static void Image_LoadTga( const char *name, unsigned char **pic, unsigned short *width, unsigned short *height, D3DFORMAT *format )
{
	int columns, rows, numPixels;
	unsigned char *pixbuf;
	int row, column;
	unsigned char *buf_p;
	char *buffer;
	TargaHeader targa_header;
	unsigned char *targa_rgba;
	int rowStep;
	unsigned char red, green, blue, alphabyte, packetHeader, j;
	int packetSize;

	LoadRawFile( name, &buffer );
	if ( !buffer )
		return;

	buf_p = (unsigned char *)buffer;

	targa_header.id_length = *buf_p++;
	targa_header.colormap_type = *buf_p++;
	targa_header.image_type = *buf_p++;

	targa_header.colormap_index = *(unsigned short *)buf_p;
	buf_p += 2;
	targa_header.colormap_length = *(unsigned short *)buf_p;
	buf_p += 2;
	targa_header.colormap_size = *buf_p++;
	targa_header.x_origin = *(unsigned short *)buf_p;
	buf_p += 4;
	targa_header.width = *(unsigned short *)buf_p;
	buf_p += 2;
	targa_header.height = *(unsigned short *)buf_p;
	buf_p += 2;
	targa_header.pixel_size = *buf_p++;
	targa_header.attributes = *buf_p++;

	if ( targa_header.image_type != 2 && targa_header.image_type != 10 && targa_header.image_type != 3 )
		throw va( "'%s': Only type 2 (RGB), 3 (gray), and 10 (RGB) TGA images supported\n", name );

	if ( targa_header.colormap_type != 0 )
		throw va( "'%s': colormaps not supported\n", name );

	if ( ( targa_header.pixel_size != 32 && targa_header.pixel_size != 24 ) && targa_header.image_type != 3 )
		throw va( "'%s': Only 24 or 32 bit images supported (no colormaps)\n", name );

	rows = targa_header.height;
	columns = targa_header.width;
	numPixels = columns * rows;

	*width = targa_header.width;
	*height = targa_header.height;
	*format = D3DFMT_A8R8G8B8;

	if ( targa_header.attributes & 0x20 )
		rowStep = 0;
	else
		rowStep = -columns * 8;

	targa_rgba = new unsigned char[numPixels * 4];
	if ( !targa_rgba )
		throw va( "Out of memory; can't allocate %i bytes to load %s", numPixels * 4, name );
	*pic = targa_rgba;

	pixbuf = targa_rgba;
	if ( rowStep < 0 )
		pixbuf += ( rows - 1 ) * columns * 4;

	buf_p += targa_header.id_length;	// skip TARGA image comment

	alphabyte = 0xff;

	if ( targa_header.image_type == 2 || targa_header.image_type == 3 )
	{
		// Uncompressed RGB or gray scale image
		for ( row = 0; row < rows; row++ )
		{
			for ( column = 0; column < columns; column++ )
			{
				blue = *buf_p++;
				if ( targa_header.pixel_size == 8 )
				{
					green = blue;
					red = blue;
				}
				else
				{
					green = *buf_p++;
					red = *buf_p++;
					if ( targa_header.pixel_size == 32 )
						alphabyte = *buf_p++;
				}
				pixbuf[0] = blue;
				pixbuf[1] = green;
				pixbuf[2] = red;
				pixbuf[3] = alphabyte;
				pixbuf += 4;
			}
			pixbuf += rowStep;
		}
	}
	else
	{
		// Runlength encoded RGB images
		assert( targa_header.image_type == 10 );

		for ( row = 0; row < rows; )
		{
			for ( column = 0; column < columns; )
			{
				packetHeader = *buf_p++;
				packetSize = 1 + ( packetHeader & 0x7f );
				if ( packetHeader & 0x80 )
				{
					// run-length packet
					blue = *buf_p++;
					green = *buf_p++;
					red = *buf_p++;
					if ( targa_header.pixel_size == 32 )
						alphabyte = *buf_p++;

					for ( j = 0; j < packetSize; j++ )
					{
						pixbuf[0] = blue;
						pixbuf[1] = green;
						pixbuf[2] = red;
						pixbuf[3] = alphabyte;
						pixbuf += 4;
						column++;
						if ( column == columns )
						{
							// run spans across rows
							column = 0;
							row++;
							if ( row == rows )
							{
								delete[] buffer;
								return;
							}
							pixbuf += rowStep;
						}
					}
				}
				else
				{
					// non run-length packet
					for ( j = 0; j < packetSize; j++ )
					{
						blue = *buf_p++;
						green = *buf_p++;
						red = *buf_p++;
						if ( targa_header.pixel_size == 32 )
							alphabyte = *buf_p++;
						pixbuf[0] = blue;
						pixbuf[1] = green;
						pixbuf[2] = red;
						pixbuf[3] = alphabyte;
						pixbuf += 4;
						column++;
						if ( column == columns )
						{
							// pixel packet run spans across rows
							column = 0;
							row++;
							if ( row == rows )
							{
								delete[] buffer;
								return;
							}
							pixbuf += rowStep;
						}
					}
				}
			}
		}
	}

	delete[] buffer;
}

/*
=============
Z_FreeJpeg
=============
*/
static void Z_FreeJpeg( void *ptr, unsigned int size )
{
	free( ptr );
}

/*
=============
ExitJpeg
=============
*/
static void ExitJpeg( void )
{
	throw va( "internal jpeg error" );
}

/*
=============
PrintfJpeg
=============
*/
static void PrintfJpeg( char *message )
{
	printf( "%s\n", message );
}

/*
=============
Image_LoadJpg
=============
*/
static void Image_LoadJpg( const char *filename, unsigned char **pic, unsigned short *width, unsigned short *height, D3DFORMAT *format )
{
	struct jpeg_decompress_struct cinfo;
	struct jpeg_error_mgr jerr;
	char *fbuffer;
	JSAMPROW row;
	unsigned char *out;
	int len;
	int rowStride;
	int i;

	len = LoadRawFile( filename, &fbuffer );
	if ( len < 0 )
		return;

	cinfo.err = jpeg_std_error( &jerr, ExitJpeg, PrintfJpeg );
	cinfo.alloc_hooks.alloc_func = malloc;
	cinfo.alloc_hooks.free_func = Z_FreeJpeg;
	jpeg_create_decompress( &cinfo );
	jpeg_memory_src( &cinfo, (unsigned char *)fbuffer, len );
	jpeg_read_header( &cinfo, TRUE );
	jpeg_start_decompress( &cinfo );

	if ( cinfo.output_width > MAX_JPEG_SIZE || cinfo.output_height > MAX_JPEG_SIZE )
	{
		jpeg_destroy_decompress( &cinfo );
		throw va( "jpeg image '%s' is larger than %i on at least one side\n", filename, MAX_JPEG_SIZE );
	}
	if ( cinfo.output_components != 3 )
	{
		jpeg_destroy_decompress( &cinfo );
		throw va( "jpeg image '%s' is not RGB\n", filename );
	}

	*width = cinfo.output_width;
	*height = cinfo.output_height;
	*format = D3DFMT_A8R8G8B8;
	out = new unsigned char[cinfo.output_height * cinfo.output_width * 4];
	if ( !out )
		throw va( "Out of memory; can't allocate %i bytes to load %s", cinfo.output_height * cinfo.output_width * 4, filename );
	*pic = out;

	rowStride = cinfo.output_width * 4;
	while ( cinfo.output_scanline < cinfo.output_height )
	{
		row = out;
		jpeg_read_scanlines( &cinfo, &row, 1 );
		// expand the RGB row to RGBA in place, from the end
		for ( i = cinfo.output_width - 1; i >= 0; i-- )
		{
			out[i * 4 + 3] = 0xff;
			out[i * 4 + 2] = out[i * cinfo.output_components + 2];
			out[i * 4 + 1] = out[i * cinfo.output_components + 1];
			out[i * 4 + 0] = out[i * cinfo.output_components + 0];
		}
		out += rowStride;
	}

	jpeg_finish_decompress( &cinfo );
	jpeg_destroy_decompress( &cinfo );
	delete fbuffer;
}

/*
=============
Image_Transpose
=============
*/
static void Image_Transpose( unsigned int *pixels, int width, int height )
{
	int i, j;
	unsigned int temp;

	if ( width != height )
		return;

	for ( i = 1; i < width; i++ )
	{
		for ( j = 0; j < i; j++ )
		{
			temp = pixels[j * width + i];
			pixels[j * width + i] = pixels[i * width + j];
			pixels[i * width + j] = temp;
		}
	}
}

/*
=============
Image_FlipHorizontal
=============
*/
static void Image_FlipHorizontal( unsigned int *pixels, int width, int height )
{
	int row;
	int i;
	unsigned int temp;

	for ( row = 0; row < height; row++ )
	{
		unsigned int *line = pixels + row * width;
		unsigned int *right = line + width - 1;
		int halfWidth = width / 2;
		for ( i = 0; i < halfWidth; i++ )
		{
			temp = line[i];
			line[i] = right[-i];
			right[-i] = temp;
		}
	}
}

/*
=============
Image_FlipVertical
=============
*/
static void Image_FlipVertical( unsigned int *pixels, int width, int height )
{
	int column;
	int i;
	unsigned int temp;

	int lastRow = ( height - 1 ) * width;

	for ( column = 0; column < width; column++ )
	{
		unsigned int *line = &pixels[column];
		for ( i = 0; i < height / 2; i++ )
		{
			temp = line[i * width];
			line[i * width] = line[lastRow - i * width];
			line[lastRow - i * width] = temp;
		}
	}
}

/*
=============
Image_CheckIwiNameLength
=============
*/
#line 1173
static void Image_CheckIwiNameLength( const char *name )
{
	char fileName[MAX_PATH];
	int length;

	assert( name );

	strcpy( fileName, SkipPath( name ) );
	if ( fileName[0] )
	{
		length = strlen( FindExtension( fileName ) ) + 1;
		if ( length )
			fileName[strlen( fileName ) - length] = 0;
	}
	length = strlen( fileName );
	if ( length > MAX_IWI_NAME - 4 )	// + ".iwi"
		throw va( "image name '%s' has file name '%s.iwi', which is longer than %i characters\n", name, fileName, MAX_IWI_NAME );
}

/*
=============
Image_LoadFromFile
=============
*/
#line 1200
static void Image_LoadFromFile( ConvertValue *import, const char *name, unsigned char **pic, unsigned short *width, unsigned short *height, D3DFORMAT *format, bool *mipmaps )
{
	const char *extension;
	const char *path;
	const char *mipIndex;
	char wildcard[MAX_PATH];
	int prefixLength;

	assert( name );
	assert( pic );
	assert( width );
	assert( height );
	assert( format );
	assert( mipmaps );

	*pic = NULL;
	*width = 0;
	*height = 0;
	*format = D3DFMT_UNKNOWN;
	*mipmaps = true;

	if ( (int)strlen( name ) >= MAX_IMAGE_NAME )
		throw va( "image name '%s' is longer than %i characters\n", name, MAX_IMAGE_NAME - 1 );

	Image_CheckIwiNameLength( name );

	extension = FindExtension( (char *)name );
	if ( !*extension )
		throw va( "image name '%s' has no extension", name );

	path = Image_GetSourcePath( import, name );
	if ( !stricmp( extension, "dds" ) )
	{
		Image_LoadDds( path, pic, width, height, format, mipmaps );
	}
	else if ( !stricmp( extension, "tga" ) )
	{
		Image_LoadTga( path, pic, width, height, format );
	}
	else
	{
		if ( stricmp( extension, "jpg" ) && stricmp( extension, "jpeg" ) )
			throw va( "image name '%s' does not have a recognized extension (dds, tga, jpg, jpeg)\n", path );
		Image_LoadJpg( path, pic, width, height, format );
	}

	if ( ( *width & ( *width - 1 ) ) || ( *height & ( *height - 1 ) ) )
		*mipmaps = false;

	Image_AddSourceImageFile( &imgLoadGlob.imageInput, import, name );

	mipIndex = strrchr( path, '#' );
	if ( mipIndex )
	{
		prefixLength = mipIndex - path + 1;
		memcpy( wildcard, path, prefixLength );
		wildcard[prefixLength] = '*';
		wildcard[prefixLength + 1] = 0;
		import->AddSourceFile( wildcard );
	}
	else
	{
		import->AddSourceFile( path );
	}
}

/*
=============
Image_Load2D
=============
*/
#line 1263
static GfxImage *Image_Load2D( ConvertValue *import, const char *name, int minMipHeight, int minMipWidth )
{
	unsigned char *pic;
	unsigned short width;
	unsigned short height;
	D3DFORMAT format;
	bool mipmaps;
	GfxImage *image;

	Image_LoadFromFile( import, name, &pic, &width, &height, &format, &mipmaps );
	image = Image_Alloc( name, MAPTYPE_2D, format, width, height );
	assert( image );
	Image_SetPixels( import, image, pic, 0, format, mipmaps, minMipHeight, minMipWidth );
	delete[] pic;
	return image;
}

/*
=============
Image_LoadCube
=============
*/
#line 1293
static GfxImage *Image_LoadCube( ConvertValue *import, const char *name )
{
	const char *suffix[6] = { "rt", "lf", "bk", "ft", "up", "dn" };
	int face[6] = { 0, 1, 2, 3, 4, 5 };
	unsigned char *pics[6];
	char altname[MAX_PATH];
	int len;
	int i;
	unsigned short width;
	unsigned short height;
	D3DFORMAT format;
	bool mipmaps;
	int faceWidth;
	int faceHeight;
	D3DFORMAT faceFormat;
	bool faceMipmaps;
	GfxImage *image;

	len = strlen( name );
	if ( len >= MAX_PATH )
		throw va( "Cube map name '%s' exceeds max path", name );

	strcpy( altname, name );
	len = FindExtension( altname ) - altname;
#line 1316
	sanityCheck( len >= 0 && len <= strlen( altname ) );
	len -= 4;
	if ( len < 0 || strnicmp( &altname[len], "_ft", 3 ) )
		throw va( "Cube map image must be the front face ('_ft' suffix, such as 'sky_ft.tga')\nImage was '%s'\n", name );
	len++;

	faceWidth = 0;
	faceHeight = 0;
	faceFormat = D3DFMT_UNKNOWN;
	faceMipmaps = false;
	for ( i = 0; i < 6; i++ )
	{
#line 1330
		assert( strlen( suffix[i] ) == 2 );
		altname[len + 0] = suffix[i][0];
		altname[len + 1] = suffix[i][1];
		Image_LoadFromFile( import, altname, &pics[i], &width, &height, &format, &mipmaps );
		if ( !pics[i] )
			throw va( "Cube map missing face image '%s'\n", altname );

		if ( i == 0 )
		{
			faceWidth = width;
			faceHeight = height;
			faceFormat = format;
			faceMipmaps = mipmaps;
			if ( faceWidth != faceHeight )
				throw va( "Cube map face images must be square ('%s')\n", altname );
		}
		else
		{
			if ( faceWidth != width || faceHeight != height )
				throw va( "Cube map face images are not all the same size ('%s')\n", altname );
			if ( faceFormat != format )
				throw va( "Cube map face images are not all the same format ('%s')\n", altname );
			if ( faceMipmaps != mipmaps )
				throw va( "Cube map face images do not all have / fail to have mipmaps ('%s')\n", altname );
		}
	}

	Image_Transpose( (unsigned int *)pics[0], faceWidth, faceHeight );
	Image_Transpose( (unsigned int *)pics[1], faceWidth, faceHeight );
	Image_FlipHorizontal( (unsigned int *)pics[1], faceWidth, faceHeight );
	Image_FlipVertical( (unsigned int *)pics[1], faceWidth, faceHeight );
	Image_FlipVertical( (unsigned int *)pics[2], faceWidth, faceHeight );
	Image_FlipHorizontal( (unsigned int *)pics[3], faceWidth, faceHeight );
	Image_Transpose( (unsigned int *)pics[4], faceWidth, faceHeight );
	Image_Transpose( (unsigned int *)pics[5], faceWidth, faceHeight );

	image = Image_Alloc( name, MAPTYPE_CUBE, faceFormat, faceWidth, faceHeight );
	for ( i = 0; i < 6; i++ )
	{
		Image_SetPixels( import, image, pics[i], face[i], image->format, faceMipmaps, 1, 1 );
		delete[] pics[i];
	}
	return image;
}

/*
=============
Image_LoadNew
=============
*/
#line 1390
static GfxImage *Image_LoadNew( ConvertValue *import, const char *name, int mapType, int minMipHeight, int minMipWidth )
{
	GfxImage *image;

	imgLoadGlob.anyChanged = true;
	memset( &imgLoadGlob.imageInput, 0, sizeof( imgLoadGlob.imageInput ) );
	imgLoadGlob.imageInput.version = IMAGE_INPUT_VERSION;

	if ( mapType == MAPTYPE_2D )
		image = Image_Load2D( import, name, minMipHeight, minMipWidth );
	else if ( mapType == MAPTYPE_CUBE )
		image = Image_LoadCube( import, name );
	else
		throw "unhandled case";

	sanityCheck( image );
	image->input = imgLoadGlob.imageInput;
	return image;
}

/*
=============
Image_Load
=============
*/
#line 1416
GfxImage *Image_Load( ConvertValue *cv, const char *name, int mapType, bool noPicmip, int minMipHeight, int minMipWidth )
{
	GfxImage *image;

	assert( name );

	image = Image_FindExisting( cv, name, mapType, noPicmip );
	if ( !image )
	{
		image = Image_LoadNew( cv, name, mapType, minMipHeight, minMipWidth );
		sanityCheck( image );
	}
	image->noPicmip &= noPicmip;
	return image;
}

/*
=============
Image_CreateConstantColor
=============
*/
#line 1434
static GfxImage *Image_CreateConstantColor( const char *name, int mapType, unsigned char r, unsigned char g, unsigned char b, unsigned char a )
{
	unsigned char pic[4 * 4 * 4];
	GfxImage *image;
	int i;

	if ( mapType != MAPTYPE_2D )
		throw va( "'%s' must be used as a 2D texture", name );

	image = Image_Alloc( name, MAPTYPE_2D, D3DFMT_A8R8G8B8, 4, 4 );
	image->isConstantColor = true;
	assert( sizeof( pic ) == image->width * image->height * image->channelCount );
	for ( i = 0; i < sizeof( pic ); i += 4 )
	{
		pic[i + 0] = b;
		pic[i + 1] = g;
		pic[i + 2] = r;
		pic[i + 3] = a;
	}
	Image_SetPixels( NULL, image, pic, 0, D3DFMT_A8R8G8B8, false, 1, 1 );
	return image;
}

/*
=============
Image_CreateWhite
=============
*/
#line 1458
static GfxImage *Image_CreateWhite( const char *name, int mapType )
{
	GfxImage *imgDef;

	imgDef = Image_CreateConstantColor( name, mapType, 255, 255, 255, 255 );
	assert( imgDef );
	return imgDef;
}

/*
=============
Image_CreateBlack
=============
*/
#line 1468
static GfxImage *Image_CreateBlack( const char *name, int mapType )
{
	GfxImage *imgDef;

	imgDef = Image_CreateConstantColor( name, mapType, 0, 0, 0, 255 );
	assert( imgDef );
	return imgDef;
}

/*
=============
Image_CreateSpecularityMap
=============
*/
#line 1490
static GfxImage *Image_CreateSpecularityMap( const char *name, int mapType )
{
	unsigned char pic[32 * 256];
	GfxImage *image;

	image = Image_Alloc( name, mapType, D3DFMT_L8, 32, 256 );
	assert( sizeof( pic ) == image->width * image->height * image->channelCount );
	BuildCosinePowerMap( 0, pic );
	Image_SetPixels( NULL, image, pic, 0, D3DFMT_L8, false, 1, 1 );
	return image;
}

/*
=============
Image_CreateHemisphericalHarmonics
=============
*/
#line 1508
static GfxImage *Image_CreateHemisphericalHarmonics( const char *name, int mapType )
{
	unsigned char pic[32 * 32 * 4];
	unsigned char *pixel;
	GfxImage *image;
	int x, y;
	float dirX, dirY, dirZ;
	float lengthSq;
	float scale;
	double harmonic;

	image = Image_Alloc( name, mapType, D3DFMT_A8R8G8B8, 32, 32 );
	assert( sizeof( pic ) == image->width * image->height * image->channelCount );
	pixel = pic;
	for ( y = 0; y < 32; y++ )
	{
		for ( x = 0; x < 32; x++ )
		{
			// texel center to [-1, 1]
			dirX = ( x + 0.5f ) / 32;
			dirX = dirX * 2 - 1;
			dirY = ( y + 0.5f ) / 32;
			dirY = dirY * 2 - 1;
			lengthSq = dirX * dirX + dirY * dirY;
			if ( lengthSq > 1.0f )
			{
				scale = 1.0f / sqrt( lengthSq );
				dirX *= scale;
				dirY *= scale;
				lengthSq = 1.0f;
			}
			dirZ = sqrt( 1.0f - lengthSq ) * 2 - 1.0f;
			harmonic = sqrt( 3.0 * ( 1.0f - dirZ * dirZ ) / ( 4.0 * M_PI * lengthSq ) );
			pixel[2] = RoundToInt( ( dirX * harmonic + 0.5 ) * 255.0 );
			pixel[1] = RoundToInt( ( dirY * harmonic + 0.5 ) * 255.0 );
			pixel[0] = RoundToInt( ( dirZ * sqrt( 3.0 / ( 4.0 * M_PI ) ) + 0.5 ) * 255.0 );
			pixel[3] = 21;
			pixel += 4;
		}
	}
	Image_SetPixels( NULL, image, pic, 0, D3DFMT_A8R8G8B8, false, 1, 1 );
	return image;
}

/*
=============
Image_LoadBuiltin
=============
*/
static GfxImage *Image_LoadBuiltin( const char *name, int mapType )
{
	if ( !stricmp( name, "$white" ) )
		return Image_CreateWhite( name, mapType );
	if ( !stricmp( name, "$black" ) )
		return Image_CreateBlack( name, mapType );
	if ( !stricmp( name, "$identityNormalMap" ) )
		return Image_CreateConstantColor( name, mapType, 128, 128, 128, 128 );
	if ( !stricmp( name, "$specularity" ) )
		return Image_CreateSpecularityMap( name, mapType );
	if ( !stricmp( name, "$hemisphericalHarmonics" ) )
		return Image_CreateHemisphericalHarmonics( name, mapType );
	throw va( "unknown builtin image '%s'", name );
}

/*
=============
Image_LoadBuiltinImage
=============
*/
#line 1569
GfxImage *Image_LoadBuiltinImage( const char *name, int mapType )
{
	GfxImage *image;

	assert( name );
	assert( name[0] == '$' );

	image = Image_FindExisting( NULL, name, mapType, true );
	if ( !image )
		image = Image_LoadBuiltin( name, mapType );
	return image;
}

/*
=============
Image_LoadPixels
=============
*/
#line 1584
void Image_LoadPixels( ConvertValue *cv, GfxImage *image )
{
	int chanIndex;
	GfxImage *chanImage;
	GfxImage *newImage;

	assert( image->pixels[0][0] == NULL );
	if ( image->compositeChannelCount )
	{
		for ( chanIndex = 0; chanIndex < image->compositeChannelCount; chanIndex++ )
		{
			chanImage = image->channels[chanIndex].image;
			if ( !chanImage->pixels[0][0] )
			{
				Image_LoadPixels( cv, chanImage );
				sanityCheck( chanImage->pixels[0][0] );
			}
		}
		Image_BuildComposite( cv, image );
		return;
	}
	if ( image->name[0] == '$' )
		newImage = Image_LoadBuiltin( image->name, image->mapType );
	else
		newImage = Image_LoadNew( cv, image->name, image->mapType, 1, 1 );
	assert( newImage->width == image->width );
	assert( newImage->height == image->height );
	assert( newImage->depth == image->depth );

	memcpy( image->pixels, newImage->pixels, sizeof( image->pixels ) );
	memset( newImage->pixels, 0, sizeof( newImage->pixels ) );
	Image_Free( newImage );
}

/*
=============
Image_MarkAnyChanged
=============
*/
void Image_MarkAnyChanged()
{
	imgLoadGlob.anyChanged = true;
}

/*
=============
Image_GetFaceCount
=============
*/
#line 1625
int Image_GetFaceCount( const GfxImage *image )
{
	assert( image );

	switch ( image->mapType )
	{
	case MAPTYPE_2D:
		return 1;

	case MAPTYPE_CUBE:
		return 6;

	default:
		sanityCheckFail( "unhandled case" );
		return 0;
	}
}

/*
=============
Image_GetIndex
=============
*/
#line 1647
static short Image_GetIndex( const GfxImage *image )
{
	short imageIndex;

	for ( imageIndex = 0; imageIndex < imgLoadGlob.loadedImageCount; imageIndex++ )
	{
		if ( imgLoadGlob.loadedImages[imageIndex] == image )
			return imageIndex;
	}
	for ( imageIndex = 0; imageIndex < imgLoadGlob.loadedImageCount; imageIndex++ )
	{
		if ( !stricmp( imgLoadGlob.loadedImages[imageIndex]->name, image->name ) )
			return imageIndex;
	}
	for ( imageIndex = 0; imageIndex < imgLoadGlob.loadedImageCount; imageIndex++ )
		printf( "image %2i: %p '%s'\n", imageIndex, imgLoadGlob.loadedImages[imageIndex], imgLoadGlob.loadedImages[imageIndex]->name );
	sanityCheckFail( va( "image %p '%s' is not among the %i loaded images", image, image->name, imgLoadGlob.loadedImageCount ) );
	return -1;
}

/*
=============
Image_GetSourcePath
=============
*/
#line 1668
const char *Image_GetSourcePath( ConvertValue *import, const char *name )
{
	static char path[MAX_PATH];

	assert( import );
	assert( name );

	if ( !strnicmp( name, import->GetSourceRootDirectory(), strlen( import->GetSourceRootDirectory() ) ) )
		strcpy( path, name );
	else
		sprintf( path, "%s%s", import->GetSourceRootDirectory(), name );
	return path;
}

/*
=============
Image_MakeRelativePath
=============
*/
#line 1688
static void Image_MakeRelativePath( ConvertValue *import, char *path )
{
	char rootDir[MAX_PATH];
	int rootLength;

	assert( path );
	assert( import );

	strcpy( rootDir, import->GetSourceRootDirectory() );
	strlwr( rootDir );
	rootLength = strlen( rootDir );
	strlwr( path );
	if ( !strnicmp( path, rootDir, rootLength ) )
	{
		strcpy( rootDir, path );
		strcpy( path, rootDir + rootLength );
	}
}

/*
=============
Image_MakeRelativeSourcePaths
=============
*/
#line 1709
void Image_MakeRelativeSourcePaths( ImageInput *input, ConvertValue *import )
{
	int sourceIndex;

	assert( input );
	assert( import );

	if ( input->sourceImageCount < 1 )
		return;

	for ( sourceIndex = 0; sourceIndex < input->sourceImageCount; sourceIndex++ )
		Image_MakeRelativePath( import, input->sourceImages[sourceIndex].name );
}

/*
=============
Image_WriteCacheDependencies
=============
*/
void Image_WriteCacheDependencies( ConvertValue *cv )
{
	const char *filename;
	FILE *fp;
	FileBuffer fbuf;
	int imageIndex;
	GfxImage *image;
	int chanIndex;

	if ( !imgLoadGlob.anyChanged )
		return;

	filename = va( "%sconvertcache\\%s%s%s", cv->GetSourceRootDirectory(), cv->GetTargetPlatformRootDirectory(), cv->GetRelativeTargetDirectory( 0 ), Image_GetNameWithoutDirPrefix( cv ) );
	fp = fopen( filename, "wb" );
	if ( !fp )
	{
		CreatePath( filename );
		fp = fopen( filename, "wb" );
		if ( !fp )
			return;
	}

	FileBuffer_Init( &fbuf );
	fbuf.bigEndian = false;
	FileBuffer_WriteLong( &fbuf, IMAGE_CACHE_VERSION );
	FileBuffer_WriteLong( &fbuf, imgLoadGlob.loadedImageCount );
	for ( imageIndex = 0; imageIndex < imgLoadGlob.loadedImageCount; imageIndex++ )
	{
		image = imgLoadGlob.loadedImages[imageIndex];
		FileBuffer_AppendData( &fbuf, image->name, sizeof( image->name ) );
		FileBuffer_WriteLong( &fbuf, image->format );
		FileBuffer_WriteLong( &fbuf, image->mapType );
		FileBuffer_WriteLong( &fbuf, image->iwiFormat );
		FileBuffer_WriteByte( &fbuf, image->isConstantColor );
		FileBuffer_WriteByte( &fbuf, image->noPicmip );
		FileBuffer_WriteShort( &fbuf, image->width );
		FileBuffer_WriteShort( &fbuf, image->height );
		FileBuffer_WriteShort( &fbuf, image->depth );
		FileBuffer_WriteLong( &fbuf, image->channelCount );
		FileBuffer_WriteLong( &fbuf, image->mipmapCount );
		FileBuffer_WriteLong( &fbuf, image->compositeChannelCount );
		FileBuffer_WriteLong( &fbuf, image->referenceChannel );
		for ( chanIndex = 0; chanIndex < image->compositeChannelCount; chanIndex++ )
		{
			FileBuffer_WriteShort( &fbuf, Image_GetIndex( image->channels[chanIndex].image ) );
			FileBuffer_WriteShort( &fbuf, image->channels[chanIndex].chanIndex );
			FileBuffer_AppendData( &fbuf, image->channels[chanIndex].remap, sizeof( image->channels[chanIndex].remap ) );
		}
		FileBuffer_AppendData( &fbuf, &image->input, image->input.sourceImageCount * sizeof( SourceImage ) + 8 );
	}

	FileBuffer_WriteToFile( &fbuf, filename, fp );
	fclose( fp );
	FileBuffer_Free( &fbuf );
}

/*
=============
Image_ReadCache
=============
*/
static bool Image_ReadCache( ConvertValue *cv, FILE *fp )
{
	int version;
	int cacheIndex;
	GfxImage *image;
	int chanIndex;
	short imageIndex;

	fread( &version, 4, 1, fp );
	if ( version != IMAGE_CACHE_VERSION )
		return false;

	fread( &imgLoadGlob.cachedImageCount, 4, 1, fp );
	if ( imgLoadGlob.cachedImageCount <= 0 || imgLoadGlob.cachedImageCount > ARRAY_COUNT( imgLoadGlob.cachedImages ) )
		return false;

	for ( cacheIndex = 0; cacheIndex < imgLoadGlob.cachedImageCount; cacheIndex++ )
	{
		imgLoadGlob.cachedImages[cacheIndex].loaded = NULL;
		imgLoadGlob.cachedImages[cacheIndex].isValidated = false;

		image = &imgLoadGlob.cachedImages[cacheIndex].image;
		fread( image->name, 1, sizeof( image->name ), fp );
		Image_MakeRelativePath( cv, image->name );
		fread( &image->format, 1, sizeof( image->format ), fp );
		fread( &image->mapType, 1, sizeof( image->mapType ), fp );
		fread( &image->iwiFormat, 1, sizeof( image->iwiFormat ), fp );
		fread( &image->isConstantColor, 1, sizeof( image->isConstantColor ), fp );
		fread( &image->noPicmip, 1, sizeof( image->noPicmip ), fp );
		image->isCachedData = true;
		fread( &image->width, 1, sizeof( image->width ), fp );
		fread( &image->height, 1, sizeof( image->height ), fp );
		fread( &image->depth, 1, sizeof( image->depth ), fp );
		fread( &image->channelCount, 1, sizeof( image->channelCount ), fp );
		fread( &image->mipmapCount, 1, sizeof( image->mipmapCount ), fp );
		fread( &image->compositeChannelCount, 1, sizeof( image->compositeChannelCount ), fp );
		fread( &image->referenceChannel, 1, sizeof( image->referenceChannel ), fp );
		for ( chanIndex = 0; chanIndex < image->compositeChannelCount; chanIndex++ )
		{
			fread( &imageIndex, 1, sizeof( imageIndex ), fp );
			image->channels[chanIndex].image = &imgLoadGlob.cachedImages[imageIndex].image;
			fread( &image->channels[chanIndex].chanIndex, 1, sizeof( image->channels[chanIndex].chanIndex ), fp );
			fread( image->channels[chanIndex].remap, 1, sizeof( image->channels[chanIndex].remap ), fp );
		}
		if ( fread( &image->input, 8, 1, fp ) != 1 )
			return false;
		if ( image->input.version != IMAGE_INPUT_VERSION )
			return false;
		if ( fread( image->input.sourceImages, sizeof( SourceImage ), image->input.sourceImageCount, fp ) != image->input.sourceImageCount )
			return false;
		Image_MakeRelativeSourcePaths( &image->input, cv );
	}

	return true;
}

/*
=============
Image_BeginConversion
=============
*/
#line 1849
void Image_BeginConversion( ConvertValue *cv )
{
	const char *filename;
	FILE *fp;

	memset( &imgLoadGlob, 0, sizeof( imgLoadGlob ) );
	sanityCheck( imgLoadGlob.anyChanged == false );
	sanityCheck( imgLoadGlob.knownFileCount == 0 );
	sanityCheck( imgLoadGlob.cachedImageCount == 0 );

	filename = va( "%sconvertcache\\%s%s%s", cv->GetSourceRootDirectory(), cv->GetTargetPlatformRootDirectory(), cv->GetRelativeTargetDirectory( 0 ), Image_GetNameWithoutDirPrefix( cv ) );
	fp = fopen( filename, "rb" );
	if ( !fp )
		return;
	if ( !Image_ReadCache( cv, fp ) )
		imgLoadGlob.cachedImageCount = 0;
	fclose( fp );
}
