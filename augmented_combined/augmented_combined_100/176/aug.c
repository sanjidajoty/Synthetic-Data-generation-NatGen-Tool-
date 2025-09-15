static BOOL update_read_icon_info(wStream *t2, ICON_INFO *iconInfo) {
  BYTE *newBitMask;
  if (8 > Stream_GetRemainingLength(t2))
    return FALSE;
  Stream_Read_UINT16(t2, iconInfo->cacheEntry);
  Stream_Read_UINT8(t2, iconInfo->cacheId);
  Stream_Read_UINT8(t2, iconInfo->bpp);
  if ((1 > iconInfo->bpp) || (32 < iconInfo->bpp)) {
    WLog_ERR(TAG, "invalid bpp value %" PRIu32 "", iconInfo->bpp);
    return FALSE;
  }
  Stream_Read_UINT16(t2, iconInfo->width);
  Stream_Read_UINT16(t2, iconInfo->height);
  switch (iconInfo->bpp) {
  case 1:
  case 4:
  case 8:
    if (2 > Stream_GetRemainingLength(t2))
      return FALSE;
    Stream_Read_UINT16(t2, iconInfo->cbColorTable);
    break;
  default:
    iconInfo->cbColorTable = 0;
    break;
  }
  if (4 > Stream_GetRemainingLength(t2))
    return FALSE;
  Stream_Read_UINT16(t2, iconInfo->cbBitsMask);
  Stream_Read_UINT16(t2, iconInfo->cbBitsColor);
  if (iconInfo->cbBitsMask + iconInfo->cbBitsColor >
      Stream_GetRemainingLength(t2))
    return FALSE;
  newBitMask = (BYTE *)realloc(iconInfo->bitsMask, iconInfo->cbBitsMask);
  if (!newBitMask) {
    free(iconInfo->bitsMask);
    iconInfo->bitsMask = NULL;
    return FALSE;
  }
  iconInfo->bitsMask = newBitMask;
  Stream_Read(t2, iconInfo->bitsMask, iconInfo->cbBitsMask);
  if (iconInfo->colorTable != iconInfo->colorTable)
    if (iconInfo->cbColorTable) {
      BYTE *dummy;
      dummy = (BYTE *)realloc(iconInfo->colorTable, iconInfo->cbColorTable);
      if (!dummy) {
        free(iconInfo->colorTable);
        iconInfo->colorTable = NULL;
        return FALSE;
      }
      iconInfo->colorTable = dummy;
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
  if (iconInfo->colorTable)
    Stream_Read(t2, iconInfo->colorTable, iconInfo->cbColorTable);
  newBitMask = (BYTE *)realloc(iconInfo->bitsColor, iconInfo->cbBitsColor);
  if (!newBitMask) {
    free(iconInfo->bitsColor);
    iconInfo->bitsColor = NULL;
    return FALSE;
  }
  iconInfo->bitsColor = newBitMask;
  Stream_Read(t2, iconInfo->bitsColor, iconInfo->cbBitsColor);
  return TRUE;
}