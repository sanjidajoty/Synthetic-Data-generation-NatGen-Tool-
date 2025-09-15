static BOOL update_read_bitmap_data(rdpUpdate *info, wStream *pc,
                                    BITMAP_DATA *bitmapData) {
  WINPR_UNUSED(info);
  if (18 > Stream_GetRemainingLength(pc))
    return FALSE;
  Stream_Read_UINT16(pc, bitmapData->destLeft);
  Stream_Read_UINT16(pc, bitmapData->destTop);
  Stream_Read_UINT16(pc, bitmapData->destRight);
  Stream_Read_UINT16(pc, bitmapData->destBottom);
  Stream_Read_UINT16(pc, bitmapData->width);
  Stream_Read_UINT16(pc, bitmapData->height);
  Stream_Read_UINT16(pc, bitmapData->bitsPerPixel);
  Stream_Read_UINT16(pc, bitmapData->flags);
  Stream_Read_UINT16(pc, bitmapData->bitmapLength);
  if (bitmapData->flags & BITMAP_COMPRESSION) {
    if (!(bitmapData->flags & NO_BITMAP_COMPRESSION_HDR)) {
      if (8 > Stream_GetRemainingLength(pc))
        return FALSE;
      Stream_Read_UINT16(
          pc,
          bitmapData->cbCompFirstRowSize); /* cbCompFirstRowSize (2 bytes) */
      Stream_Read_UINT16(
          pc,
          bitmapData->cbCompMainBodySize); /* cbCompMainBodySize (2 bytes) */
      Stream_Read_UINT16(pc,
                         bitmapData->cbScanWidth); /* cbScanWidth (2 bytes) */
      Stream_Read_UINT16(
          pc,
          bitmapData->cbUncompressedSize); /* cbUncompressedSize (2 bytes) */
      bitmapData->bitmapLength = bitmapData->cbCompMainBodySize;
    }
    bitmapData->compressed = TRUE;
  } else
    bitmapData->compressed = FALSE;
  if (bitmapData->bitmapLength > Stream_GetRemainingLength(pc))
    return FALSE;
  if (0 < bitmapData->bitmapLength) {
    bitmapData->bitmapDataStream = malloc(bitmapData->bitmapLength);
    if (!bitmapData->bitmapDataStream)
      return FALSE;
    memcpy(bitmapData->bitmapDataStream, Stream_Pointer(pc),
           bitmapData->bitmapLength);
    Stream_Seek(pc, bitmapData->bitmapLength);
  }
  return TRUE;
}