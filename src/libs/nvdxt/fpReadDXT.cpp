/* DDS Utilities 7.83 public byte/float reader family. The converter retains the private
 * error table after archive extraction. Its June palette lifetime is inferred from
 * the public debug locals and the measured compressor layout; see docs/RECONSTRUCTION_NOTES.md.
 */
#include "PICA2PSErrorMap.h"
#include "NV_Common.h"

#include "dds_reader_common.h"

static D3DFORMAT readFormat(const DDPIXELFORMAT &p, int &paletteSize, bool &alpha)
{
    alpha = true;
    paletteSize = 0;
    if (p.dwFourCC)
        return (D3DFORMAT)p.dwFourCC;
    if (p.dwFlags == (DDPF_RGB | DDPF_ALPHAPIXELS))
    {
        if (p.dwRGBBitCount == 32 && p.dwRGBAlphaBitMask == 0xff000000)
            return D3DFMT_A8R8G8B8;
        if (p.dwRGBBitCount == 16 && p.dwRGBAlphaBitMask == 0x8000)
            return D3DFMT_A1R5G5B5;
        if (p.dwRGBBitCount == 16 && p.dwRGBAlphaBitMask == 0xf000)
            return D3DFMT_A4R4G4B4;
    }
    if (p.dwFlags == DDPF_RGB)
    {
        alpha = false;
        if (p.dwRGBBitCount == 24)
            return D3DFMT_R8G8B8;
        if (p.dwRGBBitCount == 32)
            return D3DFMT_X8R8G8B8;
        if (p.dwRGBBitCount == 16 && p.dwGBitMask == 0x3e0)
            return D3DFMT_X1R5G5B5;
        if (p.dwRGBBitCount == 16 && p.dwGBitMask == 0x7e0)
            return D3DFMT_R5G6B5;
    }
    switch (p.dwFlags)
    {
    case DDPF_PALETTEINDEXED8:
        paletteSize = 256;
        return D3DFMT_P8;
    case DDPF_PALETTEINDEXED4:
        paletteSize = 16;
        return D3DFMT_P8;
    case DDPF_BUMPDUDV:
        return D3DFMT_V8U8;
    case DDPF_ALPHA:
        return D3DFMT_A8;
    case DDPF_LUMINANCE | DDPF_ALPHAPIXELS:
        return D3DFMT_A8L8;
    case DDPF_LUMINANCE:
        alpha = false;
        return D3DFMT_L8;
    default:
        return D3DFMT_UNKNOWN;
    }
}

static bool blockFormat(D3DFORMAT f)
{
    return f == D3DFMT_DXT1 || f == D3DFMT_DXT2 || f == D3DFMT_DXT3 || f == D3DFMT_DXT4 || f == D3DFMT_DXT5;
}

static unsigned mipBytes(nvDXTCompression &d, unsigned w, unsigned h, D3DFORMAT f, int colors, bool top)
{
    unsigned pixels = w * h;
    switch (f)
    {
    case D3DFMT_DXT1:
        return d.GetMipByteSize(w, h, kDXT1);
    case D3DFMT_DXT2:
    case D3DFMT_DXT3:
        return d.GetMipByteSize(w, h, kDXT3);
    case D3DFMT_DXT4:
    case D3DFMT_DXT5:
        return d.GetMipByteSize(w, h, kDXT5);
    case D3DFMT_P8:
        return (colors == 16 ? pixels / 2 : pixels) + (top ? colors * 4 : 0);
    case D3DFMT_L8:
    case D3DFMT_A8:
        return pixels;
    case D3DFMT_CxV8U8:
    case D3DFMT_A8L8:
    case D3DFMT_V8U8:
    case D3DFMT_R16F:
    case D3DFMT_R5G6B5:
    case D3DFMT_X1R5G5B5:
    case D3DFMT_A1R5G5B5:
    case D3DFMT_A4R4G4B4:
        return 2 * pixels;
    case D3DFMT_R8G8B8:
        return 3 * pixels;
    case D3DFMT_A8R8G8B8:
    case D3DFMT_X8R8G8B8:
    case D3DFMT_Q8W8V8U8:
    case D3DFMT_R32F:
        return 4 * pixels;
    case D3DFMT_A16B16G16R16F:
        return 8 * pixels;
    case D3DFMT_A32B32G32R32F:
        return 16 * pixels;
    default:
        return 0;
    }
}

static bool floatFormat(D3DFORMAT f)
{
    return f == D3DFMT_R16F || f == D3DFMT_R32F || f == D3DFMT_A16B16G16R16F || f == D3DFMT_A32B32G32R32F;
}

static void floatChannels(D3DFORMAT f, const unsigned char *data, float rgba[4])
{
    bool half = f == D3DFMT_R16F || f == D3DFMT_A16B16G16R16F;
    int count = (f == D3DFMT_R16F || f == D3DFMT_R32F) ? 1 : 4;
    for (int c = 0; c < count; ++c)
        rgba[c] = half ? nvColorConvert::HalfToFloat(((const nvhalf *)data)[c]) : ((const float *)data)[c];
    if (count == 1)
    {
        rgba[2] = rgba[1] = rgba[0];
        rgba[3] = 1.0f;
    }
}

static unsigned char expand5(unsigned v)
{
    return (unsigned char)((v << 3) | (v >> 2));
}
static unsigned char expand6(unsigned v)
{
    return (unsigned char)((v << 2) | (v >> 4));
}

static void readChannels(D3DFORMAT f, const unsigned char *data, int x, const rgba_t *palette, int colors,
                         unsigned char rgba[4])
{
    unsigned v;
    switch (f)
    {
    case D3DFMT_R8G8B8:
        rgba[0] = data[2];
        rgba[1] = data[1];
        rgba[2] = data[0];
        rgba[3] = 255;
        break;
    case D3DFMT_A8R8G8B8:
    case D3DFMT_X8R8G8B8:
        rgba[0] = data[2];
        rgba[1] = data[1];
        rgba[2] = data[0];
        rgba[3] = data[3];
        break;
    case D3DFMT_R5G6B5:
        v = *(const unsigned short *)data;
        rgba[0] = expand5(v >> 11);
        rgba[1] = expand6((v >> 5) & 63);
        rgba[2] = expand5(v & 31);
        rgba[3] = 255;
        break;
    case D3DFMT_X1R5G5B5:
    case D3DFMT_A1R5G5B5:
        v = *(const unsigned short *)data;
        rgba[0] = expand5((v >> 10) & 31);
        rgba[1] = expand5((v >> 5) & 31);
        rgba[2] = expand5(v & 31);
        rgba[3] = (f == D3DFMT_X1R5G5B5 || (v & 0x8000)) ? 255 : 0;
        break;
    case D3DFMT_A4R4G4B4:
        v = *(const unsigned short *)data;
        rgba[0] = ((v >> 8) & 15) * 17;
        rgba[1] = ((v >> 4) & 15) * 17;
        rgba[2] = (v & 15) * 17;
        rgba[3] = (v >> 12) * 17;
        break;
    case D3DFMT_P8:
        v = colors == 16 ? ((x & 1) ? *data >> 4 : *data & 15) : *data;
        memcpy(rgba, palette + v, 4);
        break;
    case D3DFMT_L8:
    case D3DFMT_A8L8:
        rgba[0] = rgba[1] = rgba[2] = data[0];
        rgba[3] = f == D3DFMT_L8 ? 255 : data[1];
        break;
    case D3DFMT_A8:
        rgba[0] = rgba[1] = rgba[2] = 0;
        rgba[3] = *data;
        break;
    default:
        memcpy(rgba, data, 4);
        break;
    }
}

static int levelCount(const DDS_HEADER &dd, int request, unsigned &stored)
{
    if (!(dd.dwFlags & DDSD_MIPMAPCOUNT) || !dd.dwMipMapCount)
    {
        stored = 1;
        return 1;
    }
    stored = dd.dwMipMapCount;
    int count = calcMaxMipmap(dd.dwWidth, dd.dwHeight);
    if (stored < (unsigned)count)
        count = stored;
    return request && request < count ? request : count;
}

void nvDXTCompression::DXTCdecode(DDS_HEADER *src, fpImage &out, D3DFORMAT f, const rgba_t *palette,
                                  int paletteSize)
{
    src->dwSize = sizeof(*src);
    unsigned w = src->dwWidth, h = src->dwHeight;
    out.resize(w, h);
    unsigned char *p = (unsigned char *)src->lpSurface;
    if (blockFormat(f))
    {
        for (unsigned y = 0; y < h; y += 4)
            for (unsigned x = 0; x < w; x += 4)
            {
                fpPixel table[8];
                if (f != D3DFMT_DXT1)
                {
                    bool explicitAlpha = f == D3DFMT_DXT2 || f == D3DFMT_DXT3;
                    if (!explicitAlpha)
                        decodeAlpha(p, table);
                    for (unsigned row = 0; row < 4 && y + row < h; ++row)
                        for (unsigned col = 0; col < 4 && x + col < w; ++col)
                        {
                            unsigned k = row * 4 + col;
                            if (explicitAlpha)
                                out(y + row, x + col).a = ((p[k / 2] >> ((k & 1) * 4)) & 15) / 15.0f;
                            else
                            {
                                unsigned shift = (k & 7) * 3;
                                unsigned char *bits = p + 2 + 3 * (k / 8);
                                unsigned packed = bits[0] | (bits[1] << 8) | (bits[2] << 16);
                                out(y + row, x + col).a = table[(packed >> shift) & 7].a;
                            }
                        }
                    p += 8;
                }
                bTransparent = false;
                decodeRGB((unsigned short *)p, table);
                p += 4;
                for (unsigned row = 0; row < 4; ++row)
                {
                    int bits = *p++;
                    for (unsigned col = 0; col < 4 && x + col < w && y + row < h; ++col, bits >>= 2)
                    {
                        fpPixel &pixel = out(y + row, x + col);
                        fpPixel &c = table[bits & 3];
                        if (f == D3DFMT_DXT1)
                        {
                            pixel = c;
                            if (bTransparent && (bits & 3) == 3)
                                bAlphaBorder = true;
                        }
                        else
                        {
                            pixel.r = c.r;
                            pixel.g = c.g;
                            pixel.b = c.b;
                        }
                    }
                }
            }
        return;
    }
    unsigned stride = mipBytes(*this, 1, 1, f, paletteSize, false);
    for (unsigned y = 0; y < h; ++y)
        for (unsigned x = 0; x < w; ++x)
        {
            fpPixel &c = out(y, x);
            if (floatFormat(f))
            {
                float channels[4];
                floatChannels(f, p, channels);
                c.r = channels[0];
                c.g = channels[1];
                c.b = channels[2];
                c.a = channels[3];
            }
            else if (f == D3DFMT_V8U8 || f == D3DFMT_CxV8U8 || f == D3DFMT_Q8W8V8U8)
            {
                c.r = nvColorConvert::SignedToFloat((signed char)p[0]);
                c.g = nvColorConvert::SignedToFloat((signed char)p[1]);
                c.b = 1.0f;
                c.a = 0.0f;
                if (f == D3DFMT_Q8W8V8U8)
                {
                    c.b = nvColorConvert::SignedToFloat((signed char)p[2]);
                    c.a = nvColorConvert::SignedToFloat((signed char)p[3]);
                }
                if (f == D3DFMT_CxV8U8)
                {
                    float z = 1.0f - (c.r * c.r + c.g * c.g);
                    c.b = z > 0.0f ? sqrt(z) : 0.0f;
                }
            }
            else
            {
                unsigned char rgba[4];
                readChannels(f, p, x, palette, paletteSize, rgba);
                c.r = nvColorConvert::UnsignedToFloat(rgba[0]);
                c.g = nvColorConvert::UnsignedToFloat(rgba[1]);
                c.b = nvColorConvert::UnsignedToFloat(rgba[2]);
                c.a = nvColorConvert::UnsignedToFloat(rgba[3]);
            }
            if (f == D3DFMT_P8 && paletteSize == 16)
                p += x & 1;
            else
                p += stride;
        }
}

D3DFORMAT nvDXTCompression::readDXTC(fpImage &out, FileReadCallback read, int request, void *user)
{
    DWORD magic;
    read(sizeof(magic), &magic, user);
    if (magic != MAKEFOURCC('D', 'D', 'S', ' '))
        return D3DFMT_UNKNOWN;
    DDS_HEADER header = {0};
    read(sizeof(header), &header, user);
    unsigned stored;
    int count = levelCount(header, request, stored);
    unsigned faces = (header.ddsCaps.dwCaps2 & DDSCAPS2_CUBEMAP_ALLFACES) ? 6 : 1;
    bool volume = (header.dwFlags & DDSD_DEPTH) != 0;
    if (volume)
        faces = header.dwDepth;
    int colors;
    bool alpha;
    D3DFORMAT f = readFormat(header.ddpfPixelFormat, colors, alpha);
    if (f == D3DFMT_UNKNOWN)
        return f;
    out.resize(faces * header.dwWidth * (count == 1 ? 1 : 2), header.dwHeight);
    out.SetToZero();
    bHasAlpha = bAlphaBorder = false;
    if (volume)
        return f;
    rgba_t localPalette[256];
    rgba_t *palette = localPalette;
    unsigned offset = 0;
    for (unsigned face = 0; face < faces; ++face)
    {
        unsigned w = header.dwWidth, h = header.dwHeight;
        for (unsigned level = 0; level < stored; ++level, w = NextMip(w), h = NextMip(h))
        {
            unsigned size = mipBytes(*this, w, h, f, colors, level == 0);
            unsigned char *data = new unsigned char[size];
            read(size, data, user);
            if ((int)level < count)
            {
                DDS_HEADER src = {0};
                src.dwSize = sizeof(src);
                src.dwFlags = DDSD_WIDTH | DDSD_HEIGHT | DDSD_PIXELFORMAT | DDSD_LPSURFACE;
                src.dwWidth = w;
                src.dwHeight = h;
                src.lpSurface = data;
                if (f == D3DFMT_P8 && level == 0)
                {
                    memcpy(palette, data, colors * 4);
                    src.lpSurface = data + colors * 4;
                }
                if (blockFormat(f))
                {
                    src.ddpfPixelFormat.dwFlags = DDPF_FOURCC;
                    src.ddpfPixelFormat.dwFourCC = 0xdeadbabe;
                    src.ddpfPixelFormat.dwRGBBitCount = header.ddpfPixelFormat.dwRGBBitCount;
                }
                else
                    src.ddpfPixelFormat = header.ddpfPixelFormat;
                fpImage mip;
                DXTCdecode(&src, mip, f, palette, colors);
                for (unsigned y = 0; y < mip.height(); ++y)
                    for (unsigned x = 0; x < mip.width(); ++x)
                        out(y, offset + x) = mip(y, x);
                offset += w;
            }
            delete[] data;
        }
    }
    return f;
}
