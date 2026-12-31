// Decode one small preview on the worker. Only square JPEG/PNG covers are accepted.
#define COBJMACROS
#include <windows.h>
#include <wincodec.h>
#include <stdint.h>

#define DROP(x) do { if (x) IUnknown_Release((IUnknown *)(x)); } while (0)
#define TRY(x) do { if (FAILED(x)) goto done; } while (0)

int32_t nv_thumbnail(const uint8_t *bytes, size_t n, uint8_t *rgba, size_t capacity) {
    const UINT side = 192;
    if (!n || n > 4 * 1024 * 1024 || capacity != side * side * 4) return 0;
    HRESULT init = CoInitializeEx(NULL, COINIT_MULTITHREADED);
    if (FAILED(init)) return 0;
    IWICImagingFactory *factory = NULL;
    IWICStream *stream = NULL;
    IWICBitmapDecoder *decoder = NULL;
    IWICBitmapFrameDecode *frame = NULL;
    IWICBitmapScaler *scaler = NULL;
    IWICFormatConverter *converter = NULL;
    UINT w, h;
    GUID format;
    int ok = 0;
    TRY(CoCreateInstance(&CLSID_WICImagingFactory, NULL, CLSCTX_INPROC_SERVER,
                         &IID_IWICImagingFactory, (void **)&factory));
    TRY(IWICImagingFactory_CreateStream(factory, &stream));
    TRY(IWICStream_InitializeFromMemory(stream, (BYTE *)bytes, (DWORD)n));
    TRY(IWICImagingFactory_CreateDecoderFromStream(factory, (IStream *)stream, NULL,
            WICDecodeMetadataCacheOnDemand, &decoder));
    TRY(IWICBitmapDecoder_GetContainerFormat(decoder, &format));
    if (!IsEqualGUID(&format, &GUID_ContainerFormatJpeg) &&
        !IsEqualGUID(&format, &GUID_ContainerFormatPng)) goto done;
    TRY(IWICBitmapDecoder_GetFrame(decoder, 0, &frame));
    TRY(IWICBitmapFrameDecode_GetSize(frame, &w, &h));
    if (!w || w != h || w > 4096) goto done;
    TRY(IWICImagingFactory_CreateBitmapScaler(factory, &scaler));
    TRY(IWICBitmapScaler_Initialize(scaler, (IWICBitmapSource *)frame, side, side, WICBitmapInterpolationModeFant));
    TRY(IWICImagingFactory_CreateFormatConverter(factory, &converter));
    TRY(IWICFormatConverter_Initialize(converter, (IWICBitmapSource *)scaler, &GUID_WICPixelFormat32bppRGBA,
            WICBitmapDitherTypeNone, NULL, 0.0, WICBitmapPaletteTypeCustom));
    TRY(IWICFormatConverter_CopyPixels(converter, NULL, side * 4, (UINT)capacity, rgba));
    ok = 1;
done:
    DROP(converter);
    DROP(scaler);
    DROP(frame);
    DROP(decoder);
    DROP(stream);
    DROP(factory);
    CoUninitialize();
    return ok;
}
