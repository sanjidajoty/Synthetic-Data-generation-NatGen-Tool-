static BOOL gdi_Bitmap_Decompress(rdpContext *test, rdpBitmap *endian,
                                  const BYTE *pSrcData, UINT32 DstWidth,
                                  UINT32 DstHeight, UINT32 self,
                                  UINT32 min_offset, BOOL height,
                                  UINT32 codecId) {
  UINT32 SrcSize = min_offset;
  rdpGdi *val = test->val;
  endian->height = FALSE;
  endian->format = val->dstFormat;
  endian->min_offset = DstWidth * DstHeight * GetBytesPerPixel(endian->format);
  endian->data = (BYTE *)_aligned_malloc(endian->min_offset, 16);
  if (!endian->data)
    return FALSE;
  if (height) {
    if (self < 32) {
      if (!interleaved_decompress(test->codecs->interleaved, pSrcData, SrcSize,
                                  DstWidth, DstHeight, self, endian->data,
                                  endian->format, 0, 0, 0, DstWidth, DstHeight,
                                  &val->palette))
        return FALSE;
    } else {
      if (!planar_decompress(test->codecs->planar, pSrcData, SrcSize, DstWidth,
                             DstHeight, endian->data, endian->format, 0, 0, 0,
                             DstWidth, DstHeight, TRUE))
        return FALSE;
    }
  } else {
    const UINT32 SrcFormat = gdi_get_pixel_format(self);
    const size_t buf_len = GetBytesPerPixel(SrcFormat);
    const size_t d = GetBytesPerPixel(endian->format);
    if ((buf_len == 0) || (d == 0))
      return FALSE;
    else {
      const size_t dstSize = SrcSize * d / buf_len;
      if (dstSize < endian->min_offset)
        return FALSE;
    }
    if (!freerdp_image_copy(endian->data, endian->format, 0, 0, 0, DstWidth,
                            DstHeight, pSrcData, SrcFormat, 0, 0, 0,
                            &val->palette, FREERDP_FLIP_VERTICAL))
      return FALSE;
  }
  return TRUE;
}