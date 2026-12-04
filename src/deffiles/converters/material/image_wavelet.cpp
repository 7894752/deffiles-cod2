#include <windows.h>
#include <string.h>
#include <limits.h>

#include "../../shared/assertive.h"
#include "utils.h"
#include "image.h"
typedef struct {
	short value;
	short bits;
} WaveletHuffmanDecode;

static const short WAVELET_ESCAPE_SYMBOL = SHRT_MIN;

#include "wavelet_tables.h"

/*
=============
Wavelet_WriteBits
=============
*/
#line 20
static void Wavelet_WriteBits( int value, int bitCount, unsigned char **output, int *bit )
{
	assert( bitCount <= 24 );
	assert( value >= 0 && value < (1 << bitCount) );
	assert( output );
	assert( *output );
	assert( *bit >= 0 && *bit < 8 );

	*(int *)*output |= value << *bit;
	*bit += bitCount;
	*output += *bit >> 3;
	*bit &= 7;
}

/*
=============
Wavelet_EncodeValue
=============
*/
#line 36
static void Wavelet_EncodeValue( const unsigned short *encodeTable, const WaveletHuffmanDecode *decodeTable,
	int value, int bias, int bitCount, unsigned char **output, int *bit )
{

	assert( (1 << bitCount) - 1 >= bias * 2 - 1 );
	assert( (1 << (bitCount - 1)) - 1 < bias * 2 - 1 );
	const int biasedValue = value + bias;
	const unsigned short index = encodeTable[biasedValue];
	sanityCheck( decodeTable[index].value == value || decodeTable[index].value == WAVELET_ESCAPE_SYMBOL );
	Wavelet_WriteBits( index, decodeTable[index].bits, output, bit );
	if ( decodeTable[index].value == WAVELET_ESCAPE_SYMBOL )
		Wavelet_WriteBits( biasedValue, bitCount, output, bit );
}

/*
=============
Wavelet_Downsample
=============
*/
static void Wavelet_Downsample( const unsigned char *src, unsigned char *dest, int width, int height, int bpp )
{
	const int stride = width * bpp;
	const int rowSkip = stride + ((width & 1) ? bpp : 0);
	for ( int y = 0; y < height; y += 2 )
	{
		for ( int x = 0; x < width; x += 2 )
		{
			for ( int chanIndex = 0; chanIndex < bpp; chanIndex++ )
			{
				*dest++ = (src[0] + src[bpp] + src[stride] + src[stride + bpp] + 2) >> 2;
				src++;
			}
			src += bpp;
		}
		src += rowSkip;
	}
}

/*
=============
Wavelet_CompressImage
=============
*/
#line 120
static int Wavelet_CompressImage( GfxImage *img, unsigned char *output, int *bytesUsed )
{
	int faceCount;
	int bpp;
	unsigned char *mipImage;
	unsigned char *outputStart;
	int bit;
	int mipLevel;
	int width;
	int height;
	int stride;
	int size;
	int mipSize;
	int face;
	const unsigned char *src;
	int x;
	int y;
	int chanIndex;
	int i;
	int coeff[4][3];
	int term[4];
	int evenOddParity;

	faceCount = Image_GetFaceCount( img );
	bpp = img->channelCount;
	mipImage = (unsigned char *)operator new( ((img->height + 1) / 2) * ((img->width + 1) / 2) * bpp );
	if ( !mipImage )
		throw va( "Out of memory; can't allocate %i bytes for wavelet mipmap", ((img->height + 1) / 2) * ((img->width + 1) / 2) * bpp );

	bit = 0;
	outputStart = output;
	for ( mipLevel = img->mipmapCount - 1; mipLevel >= 0; mipLevel-- )
	{
		width = max( 1, img->width >> mipLevel );
		height = max( 1, img->height >> mipLevel );
		if ( width == 1 || height == 1 )
		{
			size = (width + height - 1) * bpp;
			for ( face = 0; face < faceCount; face++ )
			{
				memcpy( output, img->pixels[face][mipLevel], size );
				output += size;
			}
			continue;
		}

		for ( face = 0; face < faceCount; face++ )
		{
			mipSize = (height / 2) * (width / 2) * bpp;
			Wavelet_Downsample( img->pixels[face][mipLevel], mipImage, width, height, bpp );
			if ( memcmp( img->pixels[face][mipLevel + 1], mipImage, mipSize ) )
			{
				Wavelet_WriteBits( 1, 1, &output, &bit );
				for ( i = 0; i < mipSize; i++ )
					Wavelet_EncodeValue( waveletEncodeAlpha, waveletDecodeAlpha, mipImage[i] - img->pixels[face][mipLevel + 1][i], 255, 9, &output, &bit );
			}
			else
			{
				Wavelet_WriteBits( 0, 1, &output, &bit );
			}

			src = img->pixels[face][mipLevel];
			stride = width * bpp;
			size = stride + ((width & 1) ? bpp : 0);
			for ( y = 0; y < height; y += 2 )
			{
				for ( x = 0; x < width; x += 2 )
				{
					for ( chanIndex = 0; chanIndex < bpp; chanIndex++ )
					{
#line 155
						assert( mipImage[((y / 2) * (width / 2) + (x / 2)) * bpp + chanIndex] == (src[0] + src[bpp] + src[stride] + src[stride + bpp] + 2) >> 2 );

						coeff[chanIndex][0] = src[0] + src[bpp] - src[stride] - src[stride + bpp];
						coeff[chanIndex][1] = src[0] - src[bpp] + src[stride] - src[stride + bpp];
						coeff[chanIndex][2] = src[0] - src[bpp] - src[stride] + src[stride + bpp];

#line 166
						sanityCheck( (mipImage[((y / 2) * (width / 2) + (x / 2)) * bpp + chanIndex] * 4 + 1 + coeff[chanIndex][0] + coeff[chanIndex][1] + coeff[chanIndex][2]) / 4 == src[0] );
						sanityCheck( (mipImage[((y / 2) * (width / 2) + (x / 2)) * bpp + chanIndex] * 4 + 1 + coeff[chanIndex][0] - coeff[chanIndex][1] - coeff[chanIndex][2]) / 4 == src[bpp] );
						sanityCheck( (mipImage[((y / 2) * (width / 2) + (x / 2)) * bpp + chanIndex] * 4 + 1 - coeff[chanIndex][0] + coeff[chanIndex][1] - coeff[chanIndex][2]) / 4 == src[stride] );
						sanityCheck( (mipImage[((y / 2) * (width / 2) + (x / 2)) * bpp + chanIndex] * 4 + 1 - coeff[chanIndex][0] - coeff[chanIndex][1] + coeff[chanIndex][2]) / 4 == src[stride + bpp] );

						sanityCheck( ((coeff[chanIndex][0] ^ coeff[chanIndex][1]) & 1) == 0 );
						sanityCheck( ((coeff[chanIndex][0] ^ coeff[chanIndex][2]) & 1) == 0 );
						sanityCheck( ((coeff[chanIndex][1] ^ coeff[chanIndex][2]) & 1) == 0 );

						term[0] = mipImage[((y / 2) * (width / 2) + (x / 2)) * bpp + chanIndex] * 2;
						term[1] = coeff[chanIndex][0] >> 1;
						term[2] = coeff[chanIndex][1] >> 1;
						term[3] = coeff[chanIndex][2] >> 1;
						evenOddParity = coeff[chanIndex][0] & 1;
						sanityCheck( ((term[0] + term[1] + term[2] + term[3]) >> 1) + evenOddParity == src[0] );
						sanityCheck( ((term[0] + term[1] - term[2] - term[3]) >> 1) == src[bpp] );
						sanityCheck( ((term[0] - term[1] + term[2] - term[3]) >> 1) == src[stride] );
						sanityCheck( ((term[0] - term[1] - term[2] + term[3]) >> 1) == src[stride + bpp] );

						src++;
					}
					src += bpp;

					chanIndex = 0;
					if ( bpp != 1 )
					{
						Wavelet_WriteBits( coeff[chanIndex][0] & 1, 1, &output, &bit );
						for ( i = 0; i < 3; i++ )
							Wavelet_EncodeValue( waveletEncodeColor, waveletDecodeBlue, coeff[0][i] >> 1, 255, 9, &output, &bit );
						chanIndex++;
						if ( bpp >= 3 )
						{
							for ( chanIndex = 1; chanIndex < 3; chanIndex++ )
							{
								Wavelet_WriteBits( coeff[chanIndex][0] & 1, 1, &output, &bit );
								for ( i = 0; i < 3; i++ )
									Wavelet_EncodeValue( waveletEncodeColorDelta, waveletDecodeRedGreen, (coeff[chanIndex][i] >> 1) - (coeff[0][i] >> 1), 510, 10, &output, &bit );
							}
						}
					}
					if ( bpp != 3 )
					{
						Wavelet_WriteBits( coeff[chanIndex][0] & 1, 1, &output, &bit );
						for ( i = 0; i < 3; i++ )
							Wavelet_EncodeValue( waveletEncodeAlpha, waveletDecodeAlpha, coeff[chanIndex][i] >> 1, 255, 9, &output, &bit );
					}
				}
				src += size;
			}
		}
		bytesUsed[mipLevel] = output - outputStart;
		if ( bit )
			bytesUsed[mipLevel]++;
	}

	free( mipImage );

	size = output - outputStart;
	if ( bit )
		size++;
	return size;
}

/*
=============
Image_CompressWavelet
=============
*/
#line 237
unsigned char *Image_CompressWavelet( GfxImage *img, int *bytesUsed )
{
	int faceCount;
	int size;
	unsigned char *data;

	assert( img->mipmapCount > 1 );
	assert( img->channelCount >= 1 && img->channelCount <= 4 );
	assert( img->channelCount != 1 || img->format == D3DFMT_L8 );
	assert( img->channelCount != 2 || img->format == D3DFMT_A8L8 );
	assert( img->channelCount != 3 || img->format == D3DFMT_X8R8G8B8 );
	assert( img->channelCount != 4 || img->format == D3DFMT_A8R8G8B8 );
	assert( bytesUsed );

	faceCount = Image_GetFaceCount( img );
	sanityCheck( faceCount >= 1 );

	size = img->width * img->height * img->channelCount * 4 / 3 * faceCount * 4;
	data = new unsigned char[size];
	if ( !data )
		throw va( "Out of memory; can't allocate %i bytes for wavelet compression", size );
	memset( data, 0, size );

	Wavelet_CompressImage( img, data, bytesUsed );

	return data;
}
