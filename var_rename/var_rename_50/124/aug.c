static BOOL gdi_Bitmap_Decompress(rdpContext *file_size, rdpBitmap *entries,
                                  const BYTE *pSrcData, UINT32 DstWidth,
                                  UINT32 DstHeight, UINT32 bpp, UINT32 length,
                                  BOOL compressed, UINT32 codecId) {
  UINT32 SrcSize = length;
  rdpGdi *bit = file_size->bit;
  entries->compressed = FALSE;
  entries->format = bit->dstFormat;
  entries->length = DstWidth * DstHeight * GetBytesPerPixel(entries->format);
  entries->data = (BYTE *)_aligned_malloc(entries->length, 16);
  if (!entries->data)
    return FALSE;
  if (compressed) {
    if (bpp < 32) {
      if (!interleaved_decompress(file_size->codecs->interleaved, pSrcData,
                                  SrcSize, DstWidth, DstHeight, bpp,
                                  entries->data, entries->format, 0, 0, 0,
                                  DstWidth, DstHeight, &bit->palette))
        return FALSE;
    } else {
      if (!planar_decompress(file_size->codecs->planar, pSrcData, SrcSize,
                             DstWidth, DstHeight, entries->data,
                             entries->format, 0, 0, 0, DstWidth, DstHeight,
                             TRUE))
        return FALSE;
    }
  } else {
    const UINT32 SrcFormat = gdi_get_pixel_format(bpp);
    const size_t sbpp = GetBytesPerPixel(SrcFormat);
    const size_t dummy = GetBytesPerPixel(entries->format);
    if ((sbpp == 0) || (dummy == 0))
      return FALSE;
    else {
      const size_t dstSize = SrcSize * dummy / sbpp;
      if (dstSize < entries->length)
        return FALSE;
    }
    if (!freerdp_image_copy(entries->data, entries->format, 0, 0, 0, DstWidth,
                            DstHeight, pSrcData, SrcFormat, 0, 0, 0,
                            &bit->palette, FREERDP_FLIP_VERTICAL))
      return FALSE;
  }
  return TRUE;
}