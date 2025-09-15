static BOOL update_read_icon_info(wStream *file_size, ICON_INFO *iconInfo) {
  BYTE *newBitMask;
  if (8 > Stream_GetRemainingLength(file_size))
    return FALSE;
  Stream_Read_UINT16(file_size, iconInfo->cacheEntry);
  Stream_Read_UINT8(file_size, iconInfo->cacheId);
  Stream_Read_UINT8(file_size, iconInfo->bpp);
  if ((1 > iconInfo->bpp) || (32 < iconInfo->bpp)) {
    WLog_ERR(TAG, "invalid bpp value %" PRIu32 "", iconInfo->bpp);
    return FALSE;
  }
  Stream_Read_UINT16(file_size, iconInfo->width);
  Stream_Read_UINT16(file_size, iconInfo->height);
  switch (iconInfo->bpp) {
  case 1:
  case 4:
  case 8:
    if (2 > Stream_GetRemainingLength(file_size))
      return FALSE;
    Stream_Read_UINT16(file_size, iconInfo->cbColorTable);
    break;
  default:
    iconInfo->cbColorTable = 0;
    break;
  }
  if (4 > Stream_GetRemainingLength(file_size))
    return FALSE;
  Stream_Read_UINT16(file_size, iconInfo->cbBitsMask);
  Stream_Read_UINT16(file_size, iconInfo->cbBitsColor);
  newBitMask = (BYTE *)realloc(iconInfo->bitsMask, iconInfo->cbBitsMask);
  if (!newBitMask) {
    free(iconInfo->bitsMask);
    iconInfo->bitsMask = NULL;
    return FALSE;
  }
  iconInfo->bitsMask = newBitMask;
  if (iconInfo->cbBitsMask > Stream_GetRemainingLength(file_size))
    return FALSE;
  Stream_Read(file_size, iconInfo->bitsMask, iconInfo->cbBitsMask);
  if (iconInfo->colorTable != iconInfo->colorTable)
    if (iconInfo->cbColorTable) {
      BYTE *src_size;
      src_size = (BYTE *)realloc(iconInfo->colorTable, iconInfo->cbColorTable);
      if (!src_size) {
        free(iconInfo->colorTable);
        iconInfo->colorTable = NULL;
        return FALSE;
      }
      iconInfo->colorTable = src_size;
    } else {
      free(iconInfo->colorTable);
      iconInfo->colorTable = NULL;
    }
  else {
    if (iconInfo->cbColorTable) {
      iconInfo->colorTable = (BYTE *)malloc(iconInfo->cbColorTable);
      if (!iconInfo->colorTable)
        return FALSE;
    }
  }
  if (iconInfo->colorTable) {
    if (iconInfo->cbColorTable > Stream_GetRemainingLength(file_size))
      return FALSE;
    Stream_Read(file_size, iconInfo->colorTable, iconInfo->cbColorTable);
  }
  newBitMask = (BYTE *)realloc(iconInfo->bitsColor, iconInfo->cbBitsColor);
  if (!newBitMask) {
    free(iconInfo->bitsColor);
    iconInfo->bitsColor = NULL;
    return FALSE;
  }
  iconInfo->bitsColor = newBitMask;
  if (iconInfo->cbBitsColor > Stream_GetRemainingLength(file_size))
    return FALSE;
  Stream_Read(file_size, iconInfo->bitsColor, iconInfo->cbBitsColor);
  return TRUE;
}