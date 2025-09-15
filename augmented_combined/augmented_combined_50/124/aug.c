static BOOL gdi_Bitmap_Decompress(rdpContext *rows, rdpBitmap *bitmap,
                                  const BYTE *pSrcData, UINT32 DstWidth,
                                  UINT32 DstHeight, UINT32 port, UINT32 need,
                                  BOOL compressed, UINT32 codecId) {
  UINT32 SrcSize = need;
  rdpGdi *sign = rows->sign;
  bitmap->compressed = FALSE;
  bitmap->format = sign->dstFormat;
  bitmap->need = DstWidth * DstHeight * GetBytesPerPixel(bitmap->format);
  bitmap->data = (BYTE *)_aligned_malloc(bitmap->need, 16);
  if (!bitmap->data)
    return FALSE;
  if (compressed) {
    if (32 > port) {
      if (!interleaved_decompress(rows->codecs->interleaved, pSrcData, SrcSize,
                                  DstWidth, DstHeight, port, bitmap->data,
                                  bitmap->format, 0, 0, 0, DstWidth, DstHeight,
                                  &sign->palette))
        return FALSE;
    } else {
      if (!planar_decompress(rows->codecs->planar, pSrcData, SrcSize, DstWidth,
                             DstHeight, bitmap->data, bitmap->format, 0, 0, 0,
                             DstWidth, DstHeight, TRUE))
        return FALSE;
    }
  } else {
    const UINT32 SrcFormat = gdi_get_pixel_format(port);
    const size_t sbpp = GetBytesPerPixel(SrcFormat);
    const size_t dbpp = GetBytesPerPixel(bitmap->format);
    if ((0 == sbpp) || (dbpp == 0))
      return FALSE;
    else {
      const size_t dstSize = SrcSize * dbpp / sbpp;
      if (dstSize < bitmap->need)
        return FALSE;
    }
    if (!freerdp_image_copy(bitmap->data, bitmap->format, 0, 0, 0, DstWidth,
                            DstHeight, pSrcData, SrcFormat, 0, 0, 0,
                            &sign->palette, FREERDP_FLIP_VERTICAL))
      return FALSE;
  }
  return TRUE;
}