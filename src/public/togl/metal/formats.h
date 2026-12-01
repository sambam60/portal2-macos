#pragma once

// The bitmap library uses its own enumeration for the ordinary D3D formats.
// Vendor FourCCs already have their native values.
inline D3DFORMAT MetalFormat(D3DFORMAT format) {
    switch (format) {
    case D3DFMT_INDEX16: return static_cast<D3DFORMAT>(101);
    case D3DFMT_D16: return static_cast<D3DFORMAT>(80);
    case D3DFMT_D24S8: return static_cast<D3DFORMAT>(75);
    case D3DFMT_A8R8G8B8: return static_cast<D3DFORMAT>(21);
    case D3DFMT_A4R4G4B4: return static_cast<D3DFORMAT>(26);
    case D3DFMT_X8R8G8B8: return static_cast<D3DFORMAT>(22);
    case D3DFMT_R5G6R5: return static_cast<D3DFORMAT>(23);
    case D3DFMT_X1R5G5B5: return static_cast<D3DFORMAT>(24);
    case D3DFMT_A1R5G5B5: return static_cast<D3DFORMAT>(25);
    case D3DFMT_L8: return static_cast<D3DFORMAT>(50);
    case D3DFMT_A8L8: return static_cast<D3DFORMAT>(51);
    case D3DFMT_A: return static_cast<D3DFORMAT>(28);
    case D3DFMT_DXT1: return static_cast<D3DFORMAT>(MAKEFOURCC('D','X','T','1'));
    case D3DFMT_DXT3: return static_cast<D3DFORMAT>(MAKEFOURCC('D','X','T','3'));
    case D3DFMT_DXT5: return static_cast<D3DFORMAT>(MAKEFOURCC('D','X','T','5'));
    case D3DFMT_V8U8: return static_cast<D3DFORMAT>(60);
    case D3DFMT_Q8W8V8U8: return static_cast<D3DFORMAT>(63);
    case D3DFMT_X8L8V8U8: return static_cast<D3DFORMAT>(62);
    case D3DFMT_A16B16G16R16F: return static_cast<D3DFORMAT>(113);
    case D3DFMT_A16B16G16R16: return static_cast<D3DFORMAT>(36);
    case D3DFMT_R32F: return static_cast<D3DFORMAT>(114);
    case D3DFMT_A32B32G32R32F: return static_cast<D3DFORMAT>(116);
    case D3DFMT_R8G8B8: return static_cast<D3DFORMAT>(20);
    case D3DFMT_D24X4S4: return static_cast<D3DFORMAT>(79);
    case D3DFMT_A8: return static_cast<D3DFORMAT>(28);
    case D3DFMT_R5G6B5: return static_cast<D3DFORMAT>(23);
    case D3DFMT_D15S1: return static_cast<D3DFORMAT>(73);
    case D3DFMT_D24X8: return static_cast<D3DFORMAT>(77);
    case D3DFMT_VERTEXDATA: return static_cast<D3DFORMAT>(100);
    case D3DFMT_INDEX32: return static_cast<D3DFORMAT>(102);
    case D3DFMT_D24FS8: return static_cast<D3DFORMAT>(83);
    case D3DFMT_A8B8G8R8: return static_cast<D3DFORMAT>(32);
    case D3DFMT_P8: return static_cast<D3DFORMAT>(41);
    case D3DFMT_G16R16F: return static_cast<D3DFORMAT>(112);
    case D3DFMT_G32R32F: return static_cast<D3DFORMAT>(115);
    case D3DFMT_X8B8G8R8: return static_cast<D3DFORMAT>(33);
    case D3DFMT_A2B10G10R10: return static_cast<D3DFORMAT>(31);
    case D3DFMT_A2R10G10B10: return static_cast<D3DFORMAT>(35);
    case D3DFMT_R16F: return static_cast<D3DFORMAT>(111);
    case D3DFMT_D32: return static_cast<D3DFORMAT>(71);
    case D3DFMT_UNKNOWN: return static_cast<D3DFORMAT>(0);
    default: return format;
    }
}
inline D3DFORMAT EngineFormat(D3DFORMAT format) {
    switch (static_cast<uint32_t>(format)) {
    case 0: return D3DFMT_UNKNOWN;
    case 71: return D3DFMT_D32;
    case 111: return D3DFMT_R16F;
    case 35: return D3DFMT_A2R10G10B10;
    case 31: return D3DFMT_A2B10G10R10;
    case 33: return D3DFMT_X8B8G8R8;
    case 115: return D3DFMT_G32R32F;
    case 112: return D3DFMT_G16R16F;
    case 41: return D3DFMT_P8;
    case 32: return D3DFMT_A8B8G8R8;
    case 83: return D3DFMT_D24FS8;
    case 102: return D3DFMT_INDEX32;
    case 100: return D3DFMT_VERTEXDATA;
    case 77: return D3DFMT_D24X8;
    case 73: return D3DFMT_D15S1;
    case 23: return D3DFMT_R5G6B5;
    case 28: return D3DFMT_A8;
    case 79: return D3DFMT_D24X4S4;
    case 20: return D3DFMT_R8G8B8;
    case 116: return D3DFMT_A32B32G32R32F;
    case 114: return D3DFMT_R32F;
    case 36: return D3DFMT_A16B16G16R16;
    case 113: return D3DFMT_A16B16G16R16F;
    case 62: return D3DFMT_X8L8V8U8;
    case 63: return D3DFMT_Q8W8V8U8;
    case 60: return D3DFMT_V8U8;
    case MAKEFOURCC('D','X','T','5'): return D3DFMT_DXT5;
    case MAKEFOURCC('D','X','T','3'): return D3DFMT_DXT3;
    case MAKEFOURCC('D','X','T','1'): return D3DFMT_DXT1;
    case 51: return D3DFMT_A8L8;
    case 50: return D3DFMT_L8;
    case 25: return D3DFMT_A1R5G5B5;
    case 24: return D3DFMT_X1R5G5B5;
    case 22: return D3DFMT_X8R8G8B8;
    case 26: return D3DFMT_A4R4G4B4;
    case 21: return D3DFMT_A8R8G8B8;
    case 75: return D3DFMT_D24S8;
    case 80: return D3DFMT_D16;
    case 101: return D3DFMT_INDEX16;
    default: return format;
    }
}
