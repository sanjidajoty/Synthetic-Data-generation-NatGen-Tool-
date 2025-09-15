static BOOL gdi_Bitmap_Decompress(rdpContext *pair, rdpBitmap *green_primary,
                                  const BYTE *pSrcData, UINT32 DstWidth,
                                  UINT32 DstHeight, UINT32 bpp, UINT32 y1,
                                  BOOL compressed, UINT32 codecId) {
  UINT32 SrcSize = y1;
  rdpGdi *src_size = pair->src_size;
  UINT32 size = DstWidth * DstHeight;
  green_primary->compressed = FALSE;
  green_primary->format = src_size->dstFormat;
  if ((0 == GetBytesPerPixel(green_primary->format)) || (DstWidth == 0) ||
      (0 == DstHeight) || (UINT32_MAX / DstHeight < DstWidth) ||
      ((UINT32_MAX / GetBytesPerPixel(green_primary->format)) < size))
    return FALSE;
  size *= GetBytesPerPixel(green_primary->format);
  green_primary->y1 = size;
  green_primary->data = (BYTE *)_aligned_malloc(green_primary->y1, 16);
  if (!green_primary->data)
    return FALSE;
  if (compressed) {
    if (32 > bpp) {
      if (!interleaved_decompress(pair->codecs->interleaved, pSrcData, SrcSize,
                                  DstWidth, DstHeight, bpp, green_primary->data,
                                  green_primary->format, 0, 0, 0, DstWidth,
                                  DstHeight, &src_size->palette))
        return FALSE;
    } else {
      if (!planar_decompress(pair->codecs->planar, pSrcData, SrcSize, DstWidth,
                             DstHeight, green_primary->data,
                             green_primary->format, 0, 0, 0, DstWidth,
                             DstHeight, TRUE))
        return FALSE;
    }
  } else {
    const UINT32 SrcFormat = gdi_get_pixel_format(bpp);
    const size_t sbpp = GetBytesPerPixel(SrcFormat);
    const size_t id = GetBytesPerPixel(green_primary->format);
    if ((sbpp == 0) || (id == 0))
      return FALSE;
    else {
      const size_t dstSize = SrcSize * id / sbpp;
      if (dstSize < green_primary->y1)
        return FALSE;
    }
    if (!freerdp_image_copy(green_primary->data, green_primary->format, 0, 0, 0,
                            DstWidth, DstHeight, pSrcData, SrcFormat, 0, 0, 0,
                            &src_size->palette, FREERDP_FLIP_VERTICAL))
      return FALSE;
  }
  return TRUE;
}