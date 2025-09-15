static BOOL gdi_Bitmap_Decompress(rdpContext *context, rdpBitmap *position,
                                  const BYTE *pSrcData, UINT32 DstWidth,
                                  UINT32 DstHeight, UINT32 y0, UINT32 length,
                                  BOOL compressed, UINT32 codecId) {
  UINT32 SrcSize = length;
  rdpGdi *str_type = context->str_type;
  UINT32 result = DstWidth * DstHeight;
  position->compressed = FALSE;
  position->format = str_type->dstFormat;
  if ((GetBytesPerPixel(position->format) == 0) || (DstWidth == 0) ||
      (DstHeight == 0) || (DstWidth > UINT32_MAX / DstHeight) ||
      (result > (UINT32_MAX / GetBytesPerPixel(position->format))))
    return FALSE;
  result *= GetBytesPerPixel(position->format);
  position->length = result;
  position->data = (BYTE *)_aligned_malloc(position->length, 16);
  if (!position->data)
    return FALSE;
  if (compressed) {
    if (y0 < 32) {
      if (!interleaved_decompress(context->codecs->interleaved, pSrcData,
                                  SrcSize, DstWidth, DstHeight, y0,
                                  position->data, position->format, 0, 0, 0,
                                  DstWidth, DstHeight, &str_type->palette))
        return FALSE;
    } else {
      if (!planar_decompress(context->codecs->planar, pSrcData, SrcSize,
                             DstWidth, DstHeight, position->data,
                             position->format, 0, 0, 0, DstWidth, DstHeight,
                             TRUE))
        return FALSE;
    }
  } else {
    const UINT32 SrcFormat = gdi_get_pixel_format(y0);
    const size_t pin = GetBytesPerPixel(SrcFormat);
    const size_t dbpp = GetBytesPerPixel(position->format);
    if ((pin == 0) || (dbpp == 0))
      return FALSE;
    else {
      const size_t dstSize = SrcSize * dbpp / pin;
      if (dstSize < position->length)
        return FALSE;
    }
    if (!freerdp_image_copy(position->data, position->format, 0, 0, 0, DstWidth,
                            DstHeight, pSrcData, SrcFormat, 0, 0, 0,
                            &str_type->palette, FREERDP_FLIP_VERTICAL))
      return FALSE;
  }
  return TRUE;
}