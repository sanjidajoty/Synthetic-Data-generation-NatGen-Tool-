static BOOL update_read_icon_info(wStream *mng_info, ICON_INFO *iconInfo) {
  BYTE *newBitMask;
  if (Stream_GetRemainingLength(mng_info) < 8)
    return FALSE;
  Stream_Read_UINT16(mng_info, iconInfo->cacheEntry); /* cacheEntry (2 bytes) */
  Stream_Read_UINT8(mng_info, iconInfo->cacheId);     /* cacheId (1 byte) */
  Stream_Read_UINT8(mng_info, iconInfo->bpp);         /* bpp (1 byte) */
  if ((iconInfo->bpp < 1) || (iconInfo->bpp > 32)) {
    WLog_ERR(TAG, "invalid bpp value %" PRIu32 "", iconInfo->bpp);
    return FALSE;
  }
  Stream_Read_UINT16(mng_info, iconInfo->width); /* width (2 bytes) */
  Stream_Read_UINT16(mng_info, iconInfo->height);
      /* height (2 bytes) */ /* cbColorTable is only present when bpp is 1, 4 or
                                8 */
  switch (iconInfo->bpp) {
  case 1:
  case 4:
  case 8:
    if (Stream_GetRemainingLength(mng_info) < 2)
      return FALSE;
    Stream_Read_UINT16(mng_info,
                       iconInfo->cbColorTable); /* cbColorTable (2 bytes) */
    break;
  default:
    iconInfo->cbColorTable = 0;
    break;
  }
  if (Stream_GetRemainingLength(mng_info) < 4)
    return FALSE;
  Stream_Read_UINT16(mng_info, iconInfo->cbBitsMask); /* cbBitsMask (2 bytes) */
  Stream_Read_UINT16(mng_info, iconInfo->cbBitsColor);
      /* cbBitsColor (2 bytes) */ /* bitsMask */
  newBitMask = (BYTE *)realloc(iconInfo->bitsMask, iconInfo->cbBitsMask);
  if (!newBitMask) {
    free(iconInfo->bitsMask);
    iconInfo->bitsMask = NULL;
    return FALSE;
  }
  iconInfo->bitsMask = newBitMask;
  if (Stream_GetRemainingLength(mng_info) < iconInfo->cbBitsMask)
    return FALSE;
  Stream_Read(mng_info, iconInfo->bitsMask,
              iconInfo->cbBitsMask); /* colorTable */
  if (iconInfo->colorTable == NULL) {
    if (iconInfo->cbColorTable) {
      iconInfo->colorTable = (BYTE *)malloc(iconInfo->cbColorTable);
      if (!iconInfo->colorTable)
        return FALSE;
    }
  } else if (iconInfo->cbColorTable) {
    BYTE *sdb_verdef;
    sdb_verdef = (BYTE *)realloc(iconInfo->colorTable, iconInfo->cbColorTable);
    if (!sdb_verdef) {
      free(iconInfo->colorTable);
      iconInfo->colorTable = NULL;
      return FALSE;
    }
    iconInfo->colorTable = sdb_verdef;
  } else {
    free(iconInfo->colorTable);
    iconInfo->colorTable = NULL;
  }
  if (iconInfo->colorTable) {
    if (Stream_GetRemainingLength(mng_info) < iconInfo->cbColorTable)
      return FALSE;
    Stream_Read(mng_info, iconInfo->colorTable, iconInfo->cbColorTable);
  } /* bitsColor */
  newBitMask = (BYTE *)realloc(iconInfo->bitsColor, iconInfo->cbBitsColor);
  if (!newBitMask) {
    free(iconInfo->bitsColor);
    iconInfo->bitsColor = NULL;
    return FALSE;
  }
  iconInfo->bitsColor = newBitMask;
  if (Stream_GetRemainingLength(mng_info) < iconInfo->cbBitsColor)
    return FALSE;
  Stream_Read(mng_info, iconInfo->bitsColor, iconInfo->cbBitsColor);
  return TRUE;
}