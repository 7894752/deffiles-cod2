#include <windows.h>
#include <stdio.h>
#include <string.h>

#include "../../shared/assertive.h"
#include "convert_value.h"
#include "utils.h"
#include "image.h"

extern "C" int alwaysfails;

int GetTargetPlatform();
unsigned int Com_BlockChecksum( const void *buffer, int length );

/*
=============
Image_AddSourceImage
=============
*/
#line 7
static void Image_AddSourceImage( const SourceImage *sourceImage, ImageInput *imageInput )
{
	int sourceIndex;

	assert( sourceImage );
	assert( imageInput );

	for ( sourceIndex = 0; sourceIndex < imageInput->sourceImageCount; sourceIndex++ )
	{
		if ( !strcmp( imageInput->sourceImages[sourceIndex].name, sourceImage->name ) )
			return;
	}

	sanityCheck( imageInput->sourceImageCount < ARRAY_COUNT( imageInput->sourceImages ) );
	imageInput->sourceImages[imageInput->sourceImageCount] = *sourceImage;
	imageInput->sourceImageCount++;
}

/*
=============
Image_AppendNamePart
=============
*/
#line 35
static int Image_AppendNamePart( const char *part, char *dest, int length, int destSize )
{
	const char *extension;
	int partLength;

	extension = FindExtension( (char *)part );
	if ( *extension )
	{
		extension--;
		assert( *extension == '.' );
	}
	partLength = extension - part;
	if ( length + partLength >= destSize )
		throw va( "composite name '%s...' longer than %i letters", dest, destSize - 1 );
	memcpy( dest + length, part, partLength );
	dest[length + partLength] = 0;
	return length + partLength;
}

/*
=============
Image_ShortenName
=============
*/
#line 58
static void Image_ShortenName( char *name, int length )
{
	int maxLength;

	assert( name );
	assert( length > 0 );

	maxLength = GetTargetPlatform() == CONVERTER_PLATFORM_XENON ? 30 : 52;
	if ( length > maxLength )
	{
		char *hashStart = name + maxLength - 9;
		unsigned int checksum = Com_BlockChecksum( hashStart, name + length - hashStart );
		*hashStart = '~';
		sprintf( hashStart + 1, "%08x", checksum );
	}
}

/*
=============
Image_BuildCompositeName
=============
*/
#line 102
static void Image_BuildCompositeName( const ImageComposite *composite, char *finalName, int finalNameSize )
{
	static char remapName[3];
	int length;
	int chanIndex;
	const char *lastName;
	const char *name;
	const char *channelName;
	int i;
	const unsigned char *remap;

	assert( composite );
	assert( finalName );

	finalName[0] = '~';
	finalName[1] = 0;
	length = 1;
	lastName = NULL;
	channelName = "";
	for ( chanIndex = 0; chanIndex < composite->channelCount; chanIndex++ )
	{
		name = SkipPath( composite->channels[chanIndex].image->name );
		if ( name != lastName )
		{
			if ( chanIndex )
			{
				length = Image_AppendNamePart( "&", finalName, length, finalNameSize );
			}
			length = Image_AppendNamePart( name, finalName, length, finalNameSize );
			length = Image_AppendNamePart( "-", finalName, length, finalNameSize );
			lastName = name;
		}

		if ( composite->channels[chanIndex].chanIndex < 0 )
			channelName = "l";
		else if ( composite->channels[chanIndex].chanIndex == 2 )
			channelName = "r";
		else if ( composite->channels[chanIndex].chanIndex == 1 )
			channelName = "g";
		else if ( composite->channels[chanIndex].chanIndex == 0 )
			channelName = "b";
		else if ( composite->channels[chanIndex].chanIndex == 3 )
			channelName = "a";
		else
			sanityCheckFail( "unhandled case" );
		length = Image_AppendNamePart( channelName, finalName, length, finalNameSize );

		remap = composite->channels[chanIndex].remap;
		for ( i = 0; i < 256; i++ )
		{
			if ( remap[i] != i )
			{
				sprintf( remapName, "%02i", (int)Com_BlockChecksum( remap, sizeof( composite->channels[chanIndex].remap ) ) % 100 );
				if ( remapName[0] )
					length = Image_AppendNamePart( remapName, finalName, length, finalNameSize );
				break;
			}
		}
	}
	Image_ShortenName( finalName, length );
}

/*
=============
Image_CopyChannel
=============
*/
#line 167
static void Image_CopyChannel( unsigned char *dest, int destStride, int destChannel, const unsigned char *src, int srcStride, int srcChannel, int pixelCount, const unsigned char *remap )
{
	int pixelIndex;
	unsigned char gray;

	dest += destChannel;
	if ( srcChannel < 0 )
	{
		assert( srcStride >= 3 );
		for ( pixelIndex = 0; pixelIndex != pixelCount; pixelIndex++ )
		{
			gray = ( src[0] + src[1] + src[2] + 1 ) / 3;
			*dest = remap[gray];
			dest += destStride;
			src += srcStride;
		}
	}
	else
	{
		src += srcChannel;
		for ( pixelIndex = 0; pixelIndex != pixelCount; pixelIndex++ )
		{
			*dest = remap[*src];
			dest += destStride;
			src += srcStride;
		}
	}
}

/*
=============
Image_CheckCompositeSources
=============
*/
#line 195
static void Image_CheckCompositeSources( const ImageComposite *composite )
{
	const GfxImage *refImage;
	const GfxImage *image;
	int chanIndex;

	refImage = composite->channels[composite->referenceChannel].image;
	for ( chanIndex = 0; chanIndex < composite->channelCount; chanIndex++ )
	{
		if ( chanIndex == composite->referenceChannel )
			continue;
		image = composite->channels[chanIndex].image;
		if ( image->format != D3DFMT_A8R8G8B8 )
			throw va( "compositing image: source image '%s' is not a compositable image type", image->name );
		if ( image->mapType != refImage->mapType )
			throw va( "compositing image: source images '%s' and '%s' are not the same type (2D, cubemap, etc)", composite->channels[0].image->name, image->name );
		if ( image->isConstantColor )
			continue;
		if ( image->width != refImage->width || image->height != refImage->height || image->depth != refImage->depth )
			throw va( "compositing image: source images '%s' and '%s' are not the same size", composite->channels[0].image->name, image->name );
		if ( image->mipmapCount != refImage->mipmapCount )
			throw va( "compositing image: source images '%s' and '%s' do not have the same mipmap count", composite->channels[0].image->name, image->name );
		if ( image->noPicmip != refImage->noPicmip )
			throw va( "compositing image: source images '%s' and '%s' do not have the same nopicmip setting", composite->channels[0].image->name, image->name );
	}
}

/*
=============
Image_ChannelToPixelOffset
=============
*/
#line 228
static inline int Image_ChannelToPixelOffset( int chanIndex, int channelCount )
{
	if ( channelCount < 3 || chanIndex == 3 )
		return chanIndex;

	if ( chanIndex == 0 )
		return 2;
	if ( chanIndex == 1 )
		return 1;

	sanityCheck( chanIndex == 2 );
	return 0;
}

/*
=============
Image_FillChannel
=============
*/
static inline void Image_FillChannel( unsigned char *dest, int destStride, int destChannel, int pixelCount, unsigned char value )
{
	dest += destChannel;
	for ( int pixelIndex = 0; pixelIndex != pixelCount; pixelIndex++ )
	{
		*dest = value;
		dest += destStride;
	}
}

/*
=============
Image_ConstantChannelValue
=============
*/
static inline unsigned char Image_ConstantChannelValue( const unsigned char *src, int srcChannel, const unsigned char *remap )
{
	unsigned char value;

	if ( srcChannel < 0 )
		value = ( src[0] + src[1] + src[2] + 1 ) / 3;
	else
		value = src[srcChannel];
	return remap[value];
}

/*
=============
Image_CreateComposite
=============
*/
#line 242
GfxImage *Image_CreateComposite( ConvertValue *cv, ImageComposite *composite )
{
	char name[MAX_IMAGE_NAME];
	GfxImage *refImage;
	GfxImage *newImage;
	int chanIndex;
	int sourceIndex;
	int mapType;
	short width;
	short height;
	int mipmapCount;
	D3DFORMAT format;
	const ImageInput *input;

	assert( composite );
	assert( composite->channelCount >= 1 && composite->channelCount <= 4 );

	// the first channel that is not a constant color decides the size and type of the composite
	composite->referenceChannel = 0;
	for ( chanIndex = 0; chanIndex < composite->channelCount; chanIndex++ )
	{
		if ( !composite->channels[chanIndex].image->isConstantColor )
		{
			composite->referenceChannel = chanIndex;
			break;
		}
	}

	refImage = composite->channels[composite->referenceChannel].image;
	mapType = refImage->mapType;
	width = refImage->width;
	height = refImage->height;
	mipmapCount = refImage->mipmapCount;
	if ( refImage->format != D3DFMT_A8R8G8B8 )
	{
		throw va( "compositing image: source image '%s' is not a compositable image type", refImage->name );
	}

	Image_BuildCompositeName( composite, name, sizeof( name ) );
	newImage = Image_FindExisting( cv, name, refImage->mapType, refImage->noPicmip );
	if ( newImage )
	{
		return newImage;
	}

	Image_CheckCompositeSources( composite );

	if ( composite->channelCount == 1 )
	{
		format = D3DFMT_L8;
	}
	else if ( composite->channelCount == 2 )
	{
		format = D3DFMT_A8L8;
	}
	else if ( composite->channelCount == 3 )
	{
		format = D3DFMT_X8R8G8B8;
	}
	else
	{
		if ( composite->channelCount != 4 )
			sanityCheckFail( "unhandled case" );
		format = D3DFMT_A8R8G8B8;
	}
	newImage = Image_Alloc( name, mapType, format, width, height );
	sanityCheck( newImage->pixels[0][0] == NULL );
	newImage->channelCount = composite->channelCount;
	newImage->mipmapCount = mipmapCount;
	memcpy( &newImage->compositeChannelCount, composite, sizeof( *composite ) );
	newImage->noPicmip = composite->channels[composite->referenceChannel].image->noPicmip;

	for ( chanIndex = 0; chanIndex < composite->channelCount; chanIndex++ )
	{
		input = &composite->channels[chanIndex].image->input;
		for ( sourceIndex = 0; sourceIndex < input->sourceImageCount; sourceIndex++ )
			Image_AddSourceImage( &input->sourceImages[sourceIndex], &newImage->input );
	}
	return newImage;
}

/*
=============
Image_BuildComposite
=============
*/
#line 346
void Image_BuildComposite( ConvertValue *cv, GfxImage *image )
{
	if ( image->pixels[0][0] )
		return;

	for ( int chanIndex = 0; chanIndex < image->channelCount; chanIndex++ )
	{
		if ( !image->channels[chanIndex].image->pixels[0][0] )
			Image_LoadPixels( cv, image->channels[chanIndex].image );
	}

	GfxImage *refImage = image->channels[image->referenceChannel].image;
	int mipmapCount = refImage->mipmapCount;
	short width = refImage->width;
	short height = refImage->height;
	short depth = refImage->depth;
	assert( depth == 1 );

	int faceCount = Image_GetFaceCount( image );
	for ( int mipLevel = 0; mipLevel < mipmapCount; mipLevel++ )
	{
		int mipSize = Image_GetMipSize( image->format, width, height );
		for ( int faceIndex = 0; faceIndex < faceCount; faceIndex++ )
		{
			unsigned char *pixels = new unsigned char[mipSize];
			image->pixels[faceIndex][mipLevel] = pixels;
			if ( !pixels )
				throw va( "Out of memory; can't allocate %i bytes for a mipmap", mipSize );

			int pixelCount = width * height;
			for ( int chanIndex = 0; chanIndex < image->channelCount; chanIndex++ )
			{
				GfxImage *chanImage = image->channels[chanIndex].image;
				int pixelOffset = Image_ChannelToPixelOffset( chanIndex, image->channelCount );
				int srcChannel = image->channels[chanIndex].chanIndex;
				const unsigned char *remap = image->channels[chanIndex].remap;
				if ( chanImage->isConstantColor )
				{
					const unsigned char *src = chanImage->pixels[faceIndex][0];
					unsigned char value = Image_ConstantChannelValue( src, srcChannel, remap );
					Image_FillChannel( pixels, image->channelCount, pixelOffset, pixelCount, value );
				}
				else
				{
					Image_CopyChannel( pixels, image->channelCount, pixelOffset, chanImage->pixels[faceIndex][mipLevel], chanImage->channelCount, srcChannel, pixelCount, remap );
					for ( int sourceIndex = 0; sourceIndex < chanImage->input.sourceImageCount; sourceIndex++ )
						Image_AddSourceImage( &chanImage->input.sourceImages[sourceIndex], &image->input );
				}
			}
		}

		width = max( 1, width >> 1 );
		height = max( 1, height >> 1 );
	}
}
