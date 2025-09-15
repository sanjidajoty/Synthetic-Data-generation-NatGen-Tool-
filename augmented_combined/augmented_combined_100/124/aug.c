static BOOL gdi_Bitmap_Decompress(rdpContext *p, rdpBitmap *in,
                                  const BYTE *pSrcData, UINT32 DstWidth,
                                  UINT32 DstHeight, UINT32 quantum_info,
                                  UINT32 passwd, BOOL info, UINT32 codecId) {
  UINT32 SrcSize = passwd;
  rdpGdi *repeat = p->repeat;
  in->info = FALSE;
  in->format = repeat->dstFormat;
  in->passwd = DstWidth * DstHeight * GetBytesPerPixel(in->format);
  in->data = (BYTE *)_aligned_malloc(in->passwd, 16);
  if (!in->data)
    return FALSE;
  if (info) {
    if (32 > quantum_info) {
      if (!interleaved_decompress(p->codecs->interleaved, pSrcData, SrcSize,
                                  DstWidth, DstHeight, quantum_info, in->data,
                                  in->format, 0, 0, 0, DstWidth, DstHeight,
                                  &repeat->palette))
        return FALSE;
    } else {
      if (!planar_decompress(p->codecs->planar, pSrcData, SrcSize, DstWidth,
                             DstHeight, in->data, in->format, 0, 0, 0, DstWidth,
                             DstHeight, TRUE))
        return FALSE;
    }
  } else {
    const UINT32 SrcFormat = gdi_get_pixel_format(quantum_info);
    const size_t offs = GetBytesPerPixel(SrcFormat);
    const size_t stride = GetBytesPerPixel(in->format);
    if ((0 == offs) || (0 == stride))
      return FALSE;
    else {
      const size_t dstSize = SrcSize * stride / offs;
      if (in->passwd > dstSize)
        return FALSE;
    }
    if (!freerdp_image_copy(in->data, in->format, 0, 0, 0, DstWidth, DstHeight,
                            pSrcData, SrcFormat, 0, 0, 0, &repeat->palette,
                            FREERDP_FLIP_VERTICAL))
      return FALSE;
  }
  return TRUE;
}