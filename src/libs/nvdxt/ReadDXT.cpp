/* DDS Utilities byte reader. The public 7.83 debug object decodes each pixel format in its own
 * loop. The June palette arguments are inferred from the measured compressor layout. */
#include <iostream>
#include "PICA2PSErrorMap.h"
#include "NV_Common.h"
#include "dds_reader_common.h"

void nvDXTCompression::DXTCdecode(DDS_HEADER *src, DDS_HEADER *dst, void *buffer, int depth, D3DFORMAT f,
                                  const rgba_t *palette, int colors)
{
    src->dwSize = sizeof(*src);
    dst->dwSize = sizeof(*dst);
    dst->dwFlags = DDSD_WIDTH | DDSD_HEIGHT | DDSD_PITCH | DDSD_PIXELFORMAT | DDSD_LPSURFACE;
    unsigned w = dst->dwWidth = src->dwWidth, h = dst->dwHeight = src->dwHeight;
    dst->lpSurface = buffer;
    dst->lPitch = w * 4 * depth / 8;
    DDPIXELFORMAT &pf = dst->ddpfPixelFormat;
    pf.dwSize = sizeof(pf);
    pf.dwFlags = DDPF_RGB | DDPF_ALPHAPIXELS;
    pf.dwRGBBitCount = 32;
    pf.dwRBitMask = 0xff0000;
    pf.dwGBitMask = 0xff00;
    pf.dwBBitMask = 0xff;
    pf.dwRGBAlphaBitMask = 0xff000000;
    unsigned char *p = (unsigned char *)src->lpSurface;
    switch (f)
    {
    case D3DFMT_R8G8B8: {
        for (unsigned y = 0; y < h; ++y)
            for (unsigned x = 0; x < w; ++x)
            {
                unsigned char *pixel = (unsigned char *)buffer + 4 * (y * w + x);
                pixel[0] = p[2];
                pixel[1] = p[1];
                pixel[2] = p[0];
                pixel[3] = 255;
                p += 3;
            }
        return;
    }
    case D3DFMT_A8R8G8B8:
    case D3DFMT_X8R8G8B8: {
        for (unsigned y = 0; y < h; ++y)
            for (unsigned x = 0; x < w; ++x)
            {
                unsigned char *pixel = (unsigned char *)buffer + 4 * (y * w + x);
                pixel[0] = p[2];
                pixel[1] = p[1];
                pixel[2] = p[0];
                pixel[3] = p[3];
                p += 4;
            }
        return;
    }
    case D3DFMT_R5G6B5: {
        for (unsigned y = 0; y < h; ++y)
            for (unsigned x = 0; x < w; ++x)
            {
                unsigned char *pixel = (unsigned char *)buffer + 4 * (y * w + x);
                unsigned v = *(unsigned short *)p;
                p += 2;
                pixel[0] = ((v >> 13) & 7) | ((v & 0xf800) >> 8);
                pixel[1] = ((v >> 9) & 3) | ((v & 0x7e0) >> 3);
                pixel[2] = ((v >> 2) & 7) | ((v & 31) << 3);
                pixel[3] = 255;
            }
        return;
    }
    case D3DFMT_X1R5G5B5: {
        for (unsigned y = 0; y < h; ++y)
            for (unsigned x = 0; x < w; ++x)
            {
                unsigned char *pixel = (unsigned char *)buffer + 4 * (y * w + x);
                unsigned v = *(unsigned short *)p;
                p += 2;
                pixel[0] = ((v >> 12) & 7) | ((v & 0x7c00) >> 7);
                pixel[1] = ((v >> 7) & 7) | ((v & 0x3e0) >> 2);
                pixel[2] = ((v >> 2) & 7) | ((v & 31) << 3);
                pixel[3] = 255;
            }
        return;
    }
    case D3DFMT_A1R5G5B5: {
        for (unsigned y = 0; y < h; ++y)
            for (unsigned x = 0; x < w; ++x)
            {
                unsigned char *pixel = (unsigned char *)buffer + 4 * (y * w + x);
                unsigned v = *(unsigned short *)p;
                p += 2;
                pixel[0] = ((v >> 12) & 7) | ((v & 0x7c00) >> 7);
                pixel[1] = ((v >> 7) & 7) | ((v & 0x3e0) >> 2);
                pixel[2] = ((v >> 2) & 7) | ((v & 31) << 3);
                pixel[3] = (v & 0x8000) ? 255 : 0;
            }
        return;
    }
    case D3DFMT_A4R4G4B4: {
        for (unsigned y = 0; y < h; ++y)
            for (unsigned x = 0; x < w; ++x)
            {
                unsigned char *pixel = (unsigned char *)buffer + 4 * (y * w + x);
                unsigned v = *(unsigned short *)p;
                p += 2;
                pixel[0] = ((v >> 8) & 15) * 17;
                pixel[1] = ((v >> 4) & 15) * 17;
                pixel[2] = (v & 15) * 17;
                pixel[3] = (v >> 12) * 17;
            }
        return;
    }
    case D3DFMT_A8: {
        for (unsigned y = 0; y < h; ++y)
            for (unsigned x = 0; x < w; ++x)
            {
                unsigned char *pixel = (unsigned char *)buffer + 4 * (y * w + x);
                pixel[0] = 0;
                pixel[1] = 0;
                pixel[2] = 0;
                pixel[3] = *p;
                ++p;
            }
        return;
    }
    case D3DFMT_P8: {
        for (unsigned y = 0; y < h; ++y)
            for (unsigned x = 0; x < w; ++x)
            {
                unsigned char *pixel = (unsigned char *)buffer + 4 * (y * w + x);
                int idx = colors == 16 ? ((x & 1) ? *p >> 4 : *p & 15) : *p;
                const unsigned char *q = (const unsigned char *)(palette + idx);
                pixel[0] = q[0];
                pixel[1] = q[1];
                pixel[2] = q[2];
                pixel[3] = q[3];
                if (colors != 16 || x & 1)
                    ++p;
            }
        return;
    }
    case D3DFMT_L8: {
        for (unsigned y = 0; y < h; ++y)
            for (unsigned x = 0; x < w; ++x)
            {
                unsigned char *pixel = (unsigned char *)buffer + 4 * (y * w + x);
                pixel[0] = p[0];
                pixel[1] = p[0];
                pixel[2] = p[0];
                pixel[3] = 255;
                ++p;
            }
        return;
    }
    case D3DFMT_A8L8: {
        for (unsigned y = 0; y < h; ++y)
            for (unsigned x = 0; x < w; ++x)
            {
                unsigned char *pixel = (unsigned char *)buffer + 4 * (y * w + x);
                pixel[0] = p[0];
                pixel[1] = p[0];
                pixel[2] = p[0];
                pixel[3] = p[1];
                p += 2;
            }
        return;
    }
    case D3DFMT_V8U8: {
        for (unsigned y = 0; y < h; ++y)
            for (unsigned x = 0; x < w; ++x)
            {
                unsigned char *pixel = (unsigned char *)buffer + 4 * (y * w + x);
                pixel[0] = p[0] + 128;
                pixel[1] = p[1] + 128;
                pixel[2] = 255;
                pixel[3] = 0;
                p += 2;
            }
        return;
    }
    case D3DFMT_Q8W8V8U8: {
        for (unsigned y = 0; y < h; ++y)
            for (unsigned x = 0; x < w; ++x)
            {
                unsigned char *pixel = (unsigned char *)buffer + 4 * (y * w + x);
                pixel[0] = p[0];
                pixel[1] = p[1];
                pixel[2] = p[2];
                pixel[3] = p[3];
                p += 4;
            }
        return;
    }
    case D3DFMT_CxV8U8: {
        for (unsigned y = 0; y < h; ++y)
            for (unsigned x = 0; x < w; ++x)
            {
                unsigned char *pixel = (unsigned char *)buffer + 4 * (y * w + x);
                unsigned uByte = p[0], vByte = p[1];
                float u = uByte / 127.5f, v = vByte / 127.5f;
                u = u - 1.0;
                v = v - 1.0;
                float z = 1.0f - (u * u + v * v);
                unsigned blue = (unsigned)((sqrt(z < 0 ? 0.0f : z) + 1.0f) * 127.5f);
                pixel[0] = p[0];
                pixel[1] = p[1];
                pixel[2] = blue > 255 ? 255 : blue;
                pixel[3] = 0;
                p += 2;
            }
        return;
    }
    case D3DFMT_R16F: {
        for (unsigned y = 0; y < h; ++y)
            for (unsigned x = 0; x < w; ++x)
            {
                nvColorConvert cvt;
                unsigned short *dst16 = (unsigned short *)buffer + 4 * (y * w + x);
                dst16[0] = cvt.FloatToUnsignedPS(nvColorConvert::HalfToFloat(((nvhalf *)p)[0]), 16);
                dst16[1] = cvt.FloatToUnsignedPS(nvColorConvert::HalfToFloat(((nvhalf *)p)[0]), 16);
                dst16[2] = cvt.FloatToUnsignedPS(nvColorConvert::HalfToFloat(((nvhalf *)p)[0]), 16);
                dst16[3] = cvt.FloatToUnsignedPS(1.0f, 16);
                p += 2;
            }
        return;
    }
    case D3DFMT_A16B16G16R16F: {
        for (unsigned y = 0; y < h; ++y)
            for (unsigned x = 0; x < w; ++x)
            {
                nvColorConvert cvt;
                unsigned short *dst16 = (unsigned short *)buffer + 4 * (y * w + x);
                dst16[0] = cvt.FloatToUnsignedPS(nvColorConvert::HalfToFloat(((nvhalf *)p)[0]), 16);
                dst16[1] = cvt.FloatToUnsignedPS(nvColorConvert::HalfToFloat(((nvhalf *)p)[1]), 16);
                dst16[2] = cvt.FloatToUnsignedPS(nvColorConvert::HalfToFloat(((nvhalf *)p)[2]), 16);
                dst16[3] = cvt.FloatToUnsignedPS(nvColorConvert::HalfToFloat(((nvhalf *)p)[3]), 16);
                p += 8;
            }
        return;
    }
    case D3DFMT_R32F: {
        for (unsigned y = 0; y < h; ++y)
            for (unsigned x = 0; x < w; ++x)
            {
                nvColorConvert cvt;
                unsigned short *dst16 = (unsigned short *)buffer + 4 * (y * w + x);
                dst16[0] = cvt.FloatToUnsignedPS(((float *)p)[0], 16);
                dst16[1] = cvt.FloatToUnsignedPS(((float *)p)[0], 16);
                dst16[2] = cvt.FloatToUnsignedPS(((float *)p)[0], 16);
                dst16[3] = cvt.FloatToUnsignedPS(1.0f, 16);
                p += 4;
            }
        return;
    }
    case D3DFMT_A32B32G32R32F: {
        for (unsigned y = 0; y < h; ++y)
            for (unsigned x = 0; x < w; ++x)
            {
                nvColorConvert cvt;
                unsigned short *dst16 = (unsigned short *)buffer + 4 * (y * w + x);
                dst16[0] = cvt.FloatToUnsignedPS(((float *)p)[0], 16);
                dst16[1] = cvt.FloatToUnsignedPS(((float *)p)[1], 16);
                dst16[2] = cvt.FloatToUnsignedPS(((float *)p)[2], 16);
                dst16[3] = cvt.FloatToUnsignedPS(((float *)p)[3], 16);
                p += 16;
            }
        return;
    }
    default:
        break;
    }
    {
        unsigned *dest = (unsigned *)buffer;
        for (unsigned y = 0; y < h; y += 4)
            for (unsigned x = 0; x < w; x += 4)
            {
                unsigned table[8];
                if (f != D3DFMT_DXT1)
                {
                    bool explicitAlpha = f == D3DFMT_DXT2 || f == D3DFMT_DXT3;
                    if (!explicitAlpha)
                        decodeAlpha(p, table);
                    for (unsigned row = 0; row < 4 && y + row < h; ++row)
                        for (unsigned col = 0; col < 4 && x + col < w; ++col)
                        {
                            unsigned k = row * 4 + col;
                            unsigned &pixel = dest[(y + row) * w + x + col];
                            if (explicitAlpha)
                            {
                                int a = (p[k / 2] >> ((k & 1) * 4)) & 15;
                                float alpha = (float)a / 15.0f;
                                alpha *= 255.0f;
                                pixel = ((unsigned)floor(alpha) << 24) | 0xffffff;
                            }
                            else
                            {
                                unsigned char *bits = p + 2 + 3 * (k / 8);
                                unsigned packed = bits[0] | (bits[1] << 8) | (bits[2] << 16);
                                pixel = table[(packed >> (3 * (k & 7))) & 7];
                            }
                        }
                    p += 8;
                }
                bTransparent = false;
                decodeRGB((unsigned short *)p, table);
                p += 4;
                for (unsigned row = 0; row < 4; ++row)
                {
                    unsigned bits = *p++;
                    for (unsigned col = 0; col < 4 && x + col < w && y + row < h; ++col, bits >>= 2)
                    {
                        unsigned &target = dest[(y + row) * w + x + col];
                        if (f == D3DFMT_DXT1)
                        {
                            target = table[bits & 3];
                            if (bTransparent && (bits & 3) == 3)
                                bAlphaBorder = true;
                        }
                        else
                            target = (target & 0xff000000) | (table[bits & 3] & 0xffffff);
                    }
                }
            }
        return;
    }
}

D3DFORMAT nvDXTCompression::readDXTC(imgdes &out, FileReadCallback read, int request, void *user)
{
    out.imageData = 0;
    out.width = out.height = 0;
    DWORD magic;
    read(sizeof(magic), &magic, user);
    if (magic != MAKEFOURCC('D', 'D', 'S', ' '))
        return D3DFMT_UNKNOWN;
    DDS_HEADER header = {0};
    read(sizeof(header), &header, user);
    unsigned stored = 1;
    int count = 1;
    if ((header.dwFlags & DDSD_MIPMAPCOUNT) && header.dwMipMapCount)
    {
        stored = header.dwMipMapCount;
        count = calcMaxMipmap(header.dwWidth, header.dwHeight);
        if (stored < (unsigned)count)
            count = stored;
        if (request && request < count)
            count = request;
    }
    out.nMipMapsInImage = count;
    bool volume = (header.dwFlags & DDSD_DEPTH) != 0;
    unsigned faces = (header.ddsCaps.dwCaps2 & DDSCAPS2_CUBEMAP_ALLFACES) ? 6 : 1;
    if (volume)
        faces = header.dwDepth;
    int colors;
    bool alpha;
    D3DFORMAT f = D3DFMT_UNKNOWN;

    alpha = true;
    colors = 0;
    if (header.ddpfPixelFormat.dwFourCC)
        f = (D3DFORMAT)header.ddpfPixelFormat.dwFourCC;
    else if (header.ddpfPixelFormat.dwFlags == (DDPF_RGB | DDPF_ALPHAPIXELS))
    {
        if (header.ddpfPixelFormat.dwRGBBitCount == 32 &&
            header.ddpfPixelFormat.dwRGBAlphaBitMask == 0xff000000)
            f = D3DFMT_A8R8G8B8;
        if (header.ddpfPixelFormat.dwRGBBitCount == 16 && header.ddpfPixelFormat.dwRGBAlphaBitMask == 0x8000)
            f = D3DFMT_A1R5G5B5;
        if (header.ddpfPixelFormat.dwRGBBitCount == 16 && header.ddpfPixelFormat.dwRGBAlphaBitMask == 0xf000)
            f = D3DFMT_A4R4G4B4;
    }
    else if (header.ddpfPixelFormat.dwFlags == DDPF_RGB)
    {
        alpha = false;
        if (header.ddpfPixelFormat.dwRGBBitCount == 24)
            f = D3DFMT_R8G8B8;
        if (header.ddpfPixelFormat.dwRGBBitCount == 32)
            f = D3DFMT_X8R8G8B8;
        if (header.ddpfPixelFormat.dwRGBBitCount == 16 && header.ddpfPixelFormat.dwGBitMask == 0x3e0)
            f = D3DFMT_X1R5G5B5;
        if (header.ddpfPixelFormat.dwRGBBitCount == 16 && header.ddpfPixelFormat.dwGBitMask == 0x7e0)
            f = D3DFMT_R5G6B5;
    }
    else
        switch (header.ddpfPixelFormat.dwFlags)
        {
        case DDPF_PALETTEINDEXED8:
            colors = 256;
            f = D3DFMT_P8;
            break;
        case DDPF_PALETTEINDEXED4:
            colors = 16;
            f = D3DFMT_P8;
            break;
        case DDPF_BUMPDUDV:
            f = D3DFMT_V8U8;
            break;
        case DDPF_ALPHA:
            f = D3DFMT_A8;
            break;
        case DDPF_LUMINANCE | DDPF_ALPHAPIXELS:
            f = D3DFMT_A8L8;
            break;
        case DDPF_LUMINANCE:
            alpha = false;
            f = D3DFMT_L8;
            break;
        default:
            f = D3DFMT_UNKNOWN;
            break;
        }

    if (f == D3DFMT_UNKNOWN)
        return f;
    int depth =
        (f == D3DFMT_R16F || f == D3DFMT_R32F || f == D3DFMT_A16B16G16R16F || f == D3DFMT_A32B32G32R32F) ? 32
                                                                                                         : 8;
    out.format = f;
    unsigned width = faces * header.dwWidth * (count == 1 ? 1 : 2);
    unsigned height = header.dwHeight;
    if (count != 1 &&
        (f == D3DFMT_DXT1 || f == D3DFMT_DXT2 || f == D3DFMT_DXT3 || f == D3DFMT_DXT4 || f == D3DFMT_DXT5) &&
        height < 8)
        height = 8;
    MYallocimage(&out, width, height, alpha ? 4 : 3, depth);
    out.base_width = header.dwWidth;
    bHasAlpha = bAlphaBorder = false;
    unsigned offset = 0;
    PALETTEENTRY localPalette[256];
    rgba_t *palette = (rgba_t *)localPalette;
    unsigned levels = volume ? (unsigned)count : stored;
    unsigned outer = volume ? levels : faces;
    for (unsigned major = 0; major < outer; ++major)
    {
        unsigned inner = volume ? (faces >> major) : levels;
        for (unsigned minor = 0; minor < inner; ++minor)
        {
            unsigned level = volume ? major : minor;
            unsigned w = header.dwWidth, h = header.dwHeight;
            for (unsigned l = 0; l < level; ++l)
            {
                w = NextMip(w);
                h = NextMip(h);
            }
            unsigned size;
            {
                unsigned pixels = w * h;
                switch (f)
                {
                case D3DFMT_DXT1:
                    size = GetMipByteSize(w, h, kDXT1);
                    break;
                case D3DFMT_DXT2:
                case D3DFMT_DXT3:
                    size = GetMipByteSize(w, h, kDXT3);
                    break;
                case D3DFMT_DXT4:
                case D3DFMT_DXT5:
                    size = GetMipByteSize(w, h, kDXT5);
                    break;
                case D3DFMT_P8:
                    size = (colors == 16 ? pixels / 2 : pixels) + (level == 0 ? colors * 4 : 0);
                    break;
                case D3DFMT_L8:
                case D3DFMT_A8:
                    size = pixels;
                    break;
                case D3DFMT_CxV8U8:
                case D3DFMT_A8L8:
                case D3DFMT_V8U8:
                case D3DFMT_R16F:
                case D3DFMT_R5G6B5:
                case D3DFMT_X1R5G5B5:
                case D3DFMT_A1R5G5B5:
                case D3DFMT_A4R4G4B4:
                    size = 2 * pixels;
                    break;
                case D3DFMT_R8G8B8:
                    size = 3 * pixels;
                    break;
                case D3DFMT_A8R8G8B8:
                case D3DFMT_X8R8G8B8:
                case D3DFMT_Q8W8V8U8:
                case D3DFMT_R32F:
                    size = 4 * pixels;
                    break;
                case D3DFMT_A16B16G16R16F:
                    size = 8 * pixels;
                    break;
                case D3DFMT_A32B32G32R32F:
                    size = 16 * pixels;
                    break;
                default:
                    size = 0;
                    break;
                }
            }
            if (volume && f == D3DFMT_P8 && colors == 16)
                size = w * h + (level ? 0 : colors * 4);
            if (volume && (f == D3DFMT_R16F || f == D3DFMT_R32F || f == D3DFMT_A16B16G16R16F ||
                           f == D3DFMT_A32B32G32R32F))
                depth = 16;
            unsigned char *data = new unsigned char[size];
            if (volume)
                memset(data, 0, size);
            read(size, data, user);
            if ((int)level < count)
            {
                DDS_HEADER src = {0}, dst = {0};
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
                if ((f == D3DFMT_DXT1 || f == D3DFMT_DXT2 || f == D3DFMT_DXT3 || f == D3DFMT_DXT4 ||
                     f == D3DFMT_DXT5))
                {
                    src.ddpfPixelFormat.dwFlags = DDPF_FOURCC;
                    src.ddpfPixelFormat.dwFourCC = 0xdeadbabe;
                    src.ddpfPixelFormat.dwRGBBitCount = header.ddpfPixelFormat.dwRGBBitCount;
                }
                else
                    src.ddpfPixelFormat = header.ddpfPixelFormat;
                unsigned bytes = depth / 8;
                unsigned char *pixels = new unsigned char[w * h * 4 * bytes];
                memset(pixels, 0, w * h * 4 * bytes);
                DXTCdecode(&src, &dst, pixels, depth, f, palette, colors);
                unsigned char *in = pixels;
                for (unsigned row = 0; row < dst.dwHeight; ++row)
                {
                    unsigned pitch = volume && bytes > 1 ? out.bytepitch * bytes : out.bytepitch;
                    unsigned char *target = out.imageData + row * pitch + offset * out.planes * bytes;
                    for (unsigned col = 0; col < w; ++col)
                    {
                        memcpy(target, in, out.planes * bytes);
                        if (alpha)
                        {
                            if (depth == 8 && in[3])
                                bHasAlpha = true;
                            if (depth == 16 && ((unsigned short *)in)[3])
                                bHasAlpha = true;
                            if (depth == 32 && ((float *)in)[3] != 0.0f)
                                bHasAlpha = true;
                        }
                        target += out.planes * bytes;
                        in += 4 * bytes;
                    }
                }
                offset += w;
                delete[] pixels;
            }
            delete[] data;
        }
    }
    if (alpha && (f == D3DFMT_DXT1 ? !bAlphaBorder : !bHasAlpha))
    {
        imgdes rgb;
        MYallocimage(&rgb, width, header.dwHeight, 3, depth);
        unsigned bytes = depth / 8;
        for (unsigned y = 0; y < out.height; ++y)
        {
            unsigned char *target = rgb.imageData + y * rgb.bytepitch;
            unsigned char *source = out.imageData + y * out.bytepitch;
            for (unsigned x = 0; x < out.width; ++x)
            {
                memcpy(target, source, 3 * bytes);
                target += 3 * bytes;
                source += 4 * bytes;
            }
        }
        delete[] out.imageData;
        out.imageData = rgb.imageData;
        out.bytepitch = rgb.bytepitch;
        out.planes = 3;
    }
    return f;
}
