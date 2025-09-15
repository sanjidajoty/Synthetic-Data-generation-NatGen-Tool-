static BOOL update_read_bitmap_data(rdpUpdate *update, wStream *req,
                                    BITMAP_DATA *bitmapData) {
  WINPR_UNUSED(update);
  if (Stream_GetRemainingLength(req) < 18)
    return FALSE;
  Stream_Read_UINT16(req, bitmapData->destLeft);
  Stream_Read_UINT16(req, bitmapData->destTop);
  Stream_Read_UINT16(req, bitmapData->destRight);
  Stream_Read_UINT16(req, bitmapData->destBottom);
  Stream_Read_UINT16(req, bitmapData->width);
  Stream_Read_UINT16(req, bitmapData->height);
  Stream_Read_UINT16(req, bitmapData->bitsPerPixel);
  Stream_Read_UINT16(req, bitmapData->flags);
  Stream_Read_UINT16(req, bitmapData->bitmapLength);
  if (bitmapData->flags & BITMAP_COMPRESSION) {
    if (!(bitmapData->flags & NO_BITMAP_COMPRESSION_HDR)) {
      if (Stream_GetRemainingLength(req) < 8)
        return FALSE;
      Stream_Read_UINT16(
          req,
          bitmapData->cbCompFirstRowSize); /* cbCompFirstRowSize (2 bytes) */
      Stream_Read_UINT16(
          req,
          bitmapData->cbCompMainBodySize); /* cbCompMainBodySize (2 bytes) */
      Stream_Read_UINT16(req,
                         bitmapData->cbScanWidth); /* cbScanWidth (2 bytes) */
      Stream_Read_UINT16(
          req,
          bitmapData->cbUncompressedSize); /* cbUncompressedSize (2 bytes) */
      bitmapData->bitmapLength = bitmapData->cbCompMainBodySize;
    }
    bitmapData->compressed = TRUE;
  } else
    bitmapData->compressed = FALSE;
  if (Stream_GetRemainingLength(req) < bitmapData->bitmapLength)
    return FALSE;
  if (bitmapData->bitmapLength > 0) {
    bitmapData->bitmapDataStream = malloc(bitmapData->bitmapLength);
    if (!bitmapData->bitmapDataStream)
      return FALSE;
    memcpy(bitmapData->bitmapDataStream, Stream_Pointer(req),
           bitmapData->bitmapLength);
    Stream_Seek(req, bitmapData->bitmapLength);
  }
  return TRUE;
}