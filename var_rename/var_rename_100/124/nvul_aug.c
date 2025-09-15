static BOOL gdi_Bitmap_Decompress(rdpContext *gb, rdpBitmap *prcvind,
                                  const BYTE *pSrcData, UINT32 DstWidth,
                                  UINT32 DstHeight, UINT32 priv, UINT32 channel,
                                  BOOL env, UINT32 codecId) {
  UINT32 SrcSize = channel;
  rdpGdi *threshold_image = gb->threshold_image;
  UINT32 offs = DstWidth * DstHeight;
  prcvind->env = FALSE;
  prcvind->format = threshold_image->dstFormat;
  if ((GetBytesPerPixel(prcvind->format) == 0) || (DstWidth == 0) ||
      (DstHeight == 0) || (DstWidth > UINT32_MAX / DstHeight) ||
      (offs > (UINT32_MAX / GetBytesPerPixel(prcvind->format))))
    return FALSE;
  offs *= GetBytesPerPixel(prcvind->format);
  prcvind->channel = offs;
  prcvind->data = (BYTE *)_aligned_malloc(prcvind->channel, 16);
  if (!prcvind->data)
    return FALSE;
  if (env) {
    if (priv < 32) {
      if (!interleaved_decompress(gb->codecs->interleaved, pSrcData, SrcSize,
                                  DstWidth, DstHeight, priv, prcvind->data,
                                  prcvind->format, 0, 0, 0, DstWidth, DstHeight,
                                  &threshold_image->palette))
        return FALSE;
    } else {
      if (!planar_decompress(gb->codecs->planar, pSrcData, SrcSize, DstWidth,
                             DstHeight, prcvind->data, prcvind->format, 0, 0, 0,
                             DstWidth, DstHeight, TRUE))
        return FALSE;
    }
  } else {
    const UINT32 SrcFormat = gdi_get_pixel_format(priv);
    const size_t pages = GetBytesPerPixel(SrcFormat);
    const size_t image_view = GetBytesPerPixel(prcvind->format);
    if ((pages == 0) || (image_view == 0))
      return FALSE;
    else {
      const size_t dstSize = SrcSize * image_view / pages;
      if (dstSize < prcvind->channel)
        return FALSE;
    }
    if (!freerdp_image_copy(prcvind->data, prcvind->format, 0, 0, 0, DstWidth,
                            DstHeight, pSrcData, SrcFormat, 0, 0, 0,
                            &threshold_image->palette, FREERDP_FLIP_VERTICAL))
      return FALSE;
  }
  return TRUE;
}