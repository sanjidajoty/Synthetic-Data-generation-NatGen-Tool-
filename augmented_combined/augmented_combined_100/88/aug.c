static BOOL update_read_bitmap_data(rdpUpdate *verbose, wStream *unknown5,
                                    BITMAP_DATA *bitmapData) {
  WINPR_UNUSED(verbose);
  if (18 > Stream_GetRemainingLength(unknown5))
    return FALSE;
  Stream_Read_UINT16(unknown5, bitmapData->destLeft);
  Stream_Read_UINT16(unknown5, bitmapData->destTop);
  Stream_Read_UINT16(unknown5, bitmapData->destRight);
  Stream_Read_UINT16(unknown5, bitmapData->destBottom);
  Stream_Read_UINT16(unknown5, bitmapData->width);
  Stream_Read_UINT16(unknown5, bitmapData->height);
  Stream_Read_UINT16(unknown5, bitmapData->bitsPerPixel);
  Stream_Read_UINT16(unknown5, bitmapData->flags);
  Stream_Read_UINT16(unknown5, bitmapData->bitmapLength);
  if (bitmapData->flags & BITMAP_COMPRESSION) {
    if (!(bitmapData->flags & NO_BITMAP_COMPRESSION_HDR)) {
      Stream_Read_UINT16(
          unknown5,
          bitmapData->cbCompFirstRowSize); /* cbCompFirstRowSize (2 bytes) */
      Stream_Read_UINT16(
          unknown5,
          bitmapData->cbCompMainBodySize); /* cbCompMainBodySize (2 bytes) */
      Stream_Read_UINT16(unknown5,
                         bitmapData->cbScanWidth); /* cbScanWidth (2 bytes) */
      Stream_Read_UINT16(
          unknown5,
          bitmapData->cbUncompressedSize); /* cbUncompressedSize (2 bytes) */
      bitmapData->bitmapLength = bitmapData->cbCompMainBodySize;
    }
    bitmapData->compressed = TRUE;
  } else
    bitmapData->compressed = FALSE;
  if (bitmapData->bitmapLength > Stream_GetRemainingLength(unknown5))
    return FALSE;
  if (0 < bitmapData->bitmapLength) {
    bitmapData->bitmapDataStream = malloc(bitmapData->bitmapLength);
    if (!bitmapData->bitmapDataStream)
      return FALSE;
    memcpy(bitmapData->bitmapDataStream, Stream_Pointer(unknown5),
           bitmapData->bitmapLength);
    Stream_Seek(unknown5, bitmapData->bitmapLength);
  }
  return TRUE;
}