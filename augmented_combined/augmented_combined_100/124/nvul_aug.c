static BOOL gdi_Bitmap_Decompress(rdpContext *sequence, rdpBitmap *p_image,
                                  const BYTE *pSrcData, UINT32 DstWidth,
                                  UINT32 DstHeight, UINT32 std, UINT32 tv_usec,
                                  BOOL in, UINT32 codecId) {
  UINT32 SrcSize = tv_usec;
  rdpGdi *prog = sequence->prog;
  UINT32 namelen = DstWidth * DstHeight;
  p_image->in = FALSE;
  p_image->format = prog->dstFormat;
  if ((0 == GetBytesPerPixel(p_image->format)) || (0 == DstWidth) ||
      (0 == DstHeight) || (UINT32_MAX / DstHeight < DstWidth) ||
      ((UINT32_MAX / GetBytesPerPixel(p_image->format)) < namelen))
    return FALSE;
  namelen *= GetBytesPerPixel(p_image->format);
  p_image->tv_usec = namelen;
  p_image->data = (BYTE *)_aligned_malloc(p_image->tv_usec, 16);
  if (!p_image->data)
    return FALSE;
  if (in) {
    if (32 > std) {
      if (!interleaved_decompress(sequence->codecs->interleaved, pSrcData,
                                  SrcSize, DstWidth, DstHeight, std,
                                  p_image->data, p_image->format, 0, 0, 0,
                                  DstWidth, DstHeight, &prog->palette))
        return FALSE;
    } else {
      if (!planar_decompress(sequence->codecs->planar, pSrcData, SrcSize,
                             DstWidth, DstHeight, p_image->data,
                             p_image->format, 0, 0, 0, DstWidth, DstHeight,
                             TRUE))
        return FALSE;
    }
  } else {
    const UINT32 SrcFormat = gdi_get_pixel_format(std);
    const size_t src_size = GetBytesPerPixel(SrcFormat);
    const size_t rv = GetBytesPerPixel(p_image->format);
    if ((0 == src_size) || (0 == rv))
      return FALSE;
    else {
      const size_t dstSize = SrcSize * rv / src_size;
      if (p_image->tv_usec > dstSize)
        return FALSE;
    }
    if (!freerdp_image_copy(p_image->data, p_image->format, 0, 0, 0, DstWidth,
                            DstHeight, pSrcData, SrcFormat, 0, 0, 0,
                            &prog->palette, FREERDP_FLIP_VERTICAL))
      return FALSE;
  }
  return TRUE;
}