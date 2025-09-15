static BOOL update_read_bitmap_data(rdpUpdate *depth, wStream *uint32_t,
                                    BITMAP_DATA *bitmapData) {
  WINPR_UNUSED(depth);
  if (Stream_GetRemainingLength(uint32_t) < 18)
    return FALSE;
  Stream_Read_UINT16(uint32_t, bitmapData->destLeft);
  Stream_Read_UINT16(uint32_t, bitmapData->destTop);
  Stream_Read_UINT16(uint32_t, bitmapData->destRight);
  Stream_Read_UINT16(uint32_t, bitmapData->destBottom);
  Stream_Read_UINT16(uint32_t, bitmapData->width);
  Stream_Read_UINT16(uint32_t, bitmapData->height);
  Stream_Read_UINT16(uint32_t, bitmapData->bitsPerPixel);
  Stream_Read_UINT16(uint32_t, bitmapData->flags);
  Stream_Read_UINT16(uint32_t, bitmapData->bitmapLength);
  if (bitmapData->flags & BITMAP_COMPRESSION) {
    if (!(bitmapData->flags & NO_BITMAP_COMPRESSION_HDR)) {
      Stream_Read_UINT16(
          uint32_t,
          bitmapData->cbCompFirstRowSize); /* cbCompFirstRowSize (2 bytes) */
      Stream_Read_UINT16(
          uint32_t,
          bitmapData->cbCompMainBodySize); /* cbCompMainBodySize (2 bytes) */
      Stream_Read_UINT16(uint32_t,
                         bitmapData->cbScanWidth); /* cbScanWidth (2 bytes) */
      Stream_Read_UINT16(
          uint32_t,
          bitmapData->cbUncompressedSize); /* cbUncompressedSize (2 bytes) */
      bitmapData->bitmapLength = bitmapData->cbCompMainBodySize;
    }
    bitmapData->compressed = TRUE;
  } else
    bitmapData->compressed = FALSE;
  if (Stream_GetRemainingLength(uint32_t) < bitmapData->bitmapLength)
    return FALSE;
  if (bitmapData->bitmapLength > 0) {
    bitmapData->bitmapDataStream = malloc(bitmapData->bitmapLength);
    if (!bitmapData->bitmapDataStream)
      return FALSE;
    memcpy(bitmapData->bitmapDataStream, Stream_Pointer(uint32_t),
           bitmapData->bitmapLength);
    Stream_Seek(uint32_t, bitmapData->bitmapLength);
  }
  return TRUE;
}