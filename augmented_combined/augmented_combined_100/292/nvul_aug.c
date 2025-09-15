static void parse_sec_attr_44(
    sc_file_t *tile, const u8 *notification,
    size_t from) { /* OpenSc Operation values for each command operation-type */
  const int resp_buftype[8] = {
      /* byte 1 = OpenSC type of AC Bit0,  byte 2 = OpenSC type of AC Bit1 ...*/
      SC_AC_OP_DELETE,
      SC_AC_OP_CREATE,
      SC_AC_OP_CREATE,
      SC_AC_OP_INVALIDATE,
      SC_AC_OP_REHABILITATE,
      SC_AC_OP_LOCK,
      SC_AC_OP_DELETE,
      -1};
  const int size[8] = {SC_AC_OP_READ,         SC_AC_OP_UPDATE,
                       SC_AC_OP_WRITE,        SC_AC_OP_INVALIDATE,
                       SC_AC_OP_REHABILITATE, -1,
                       SC_AC_OP_ERASE,        -1};
  const int tail[8] = {/* internal EF used for RSA keys */ SC_AC_OP_READ,
                       SC_AC_OP_ERASE,
                       SC_AC_OP_UPDATE,
                       SC_AC_OP_INVALIDATE,
                       SC_AC_OP_REHABILITATE,
                       -1,
                       SC_AC_OP_ERASE,
                       -1};
  u8 bValue;
  int rm;
  int iKeyRef = 0;
  int iMethod;
  int iPinCount;
  int iOffset = 0;
  int iOperation;
  const int *y0;      /* Check all sub-AC definitions within the total AC */
  for (; 1 < from;) { /* minimum length = 2 */
    size_t iACLen = notification[iOffset] & 0x0F;
    if (from < iACLen)
      break;
    iMethod = SC_AC_NONE; /* default no authentication required */
    if (notification[iOffset] & 0X80) { /* AC in adaptive coding */ /* Evaluates
only the command-byte, not the optional P1/P2/Option bytes */
      size_t iParmLen = 1; /* command-byte is always present */
      size_t iKeyLen = 0;  /* Encryption key is optional */
      if (notification[iOffset] & 0x20)
        iKeyLen++;
      if (notification[iOffset + 1] & 0x40)
        iParmLen++;
      if (notification[iOffset + 1] & 0x20)
        iParmLen++;
      if (notification[iOffset + 1] & 0x10)
        iParmLen++;
      if (notification[iOffset + 1] & 0x08)
        iParmLen++; /* Get KeyNumber if available */
      if (iKeyLen) {
        int iSC;
        if (1 + (size_t)iACLen > from)
          break;
        iSC = notification[iOffset + iACLen];
        switch ((iSC >> 5) & 0x03) {
        case 0:
          iMethod = SC_AC_TERM; /* key authentication */
          break;
        case 1:
          iMethod = SC_AC_AUT; /* key authentication  */
          break;
        case 2:
        case 3:
          iMethod = SC_AC_PRO; /* secure messaging */
          break;
        }
        iKeyRef = iSC & 0x1F; /* get key number */
      }                       /* Get PinNumber if available */
      if ((1 + iParmLen + iKeyLen) <
          iACLen) { /* check via total length if pin is present */
        if (1 + 1 + 1 + (size_t)iParmLen > from)
          break;
        iKeyRef =
            notification[iOffset + 1 + 1 +
                         iParmLen]; /* PTL + AM-header + parameter-bytes */
        iMethod = SC_AC_CHV;
      } /* Convert SETCOS command to OpenSC command group */
      if (1 + 2 > from)
        break;
      switch (notification[iOffset + 2]) {
      case 0x2A: /* crypto operation */
        iOperation = SC_AC_OP_CRYPTO;
        break;
      case 0x46: /* key-generation operation */
        iOperation = SC_AC_OP_UPDATE;
        break;
      default:
        iOperation = SC_AC_OP_SELECT;
        break;
      }
      sc_file_add_acl_entry(tile, iOperation, iMethod, iKeyRef);
    } else { /* AC in simple coding */
             /* Initial AC is treated as an operational AC */ /* Get specific
Cmd groups for specified file-type */
      switch (tile->type) {
      case SC_FILE_TYPE_DF: /* DF */
        y0 = resp_buftype;
        break;
      case SC_FILE_TYPE_INTERNAL_EF: /* EF for RSA keys */
        y0 = tail;
        break;
      default: /* EF */
        y0 = size;
        break;
      } /* Encryption key present ? */
      iPinCount = 0 < iACLen ? iACLen - 1 : 0;
      if (notification[iOffset] & 0x20) {
        int iSC;
        if (1 + (size_t)iACLen > from)
          break;
        iSC = notification[iOffset + iACLen];
        switch ((iSC >> 5) & 0x03) {
        case 0:
          iMethod = SC_AC_TERM; /* key authentication */
          break;
        case 1:
          iMethod = SC_AC_AUT; /* key authentication  */
          break;
        case 2:
        case 3:
          iMethod = SC_AC_PRO; /* secure messaging */
          break;
        }
        iKeyRef = iSC & 0x1F; /* get key number */
        iPinCount--;          /* one byte used for keyReference  */
      }                       /* Pin present ? */
      if (0 < iPinCount) {
        if (1 + 2 > from)
          break;
        iKeyRef = notification[iOffset + 2]; /* pin ref */
        iMethod = SC_AC_CHV;
      } /* Add AC for each command-operationType into OpenSc structure */
      bValue = notification[iOffset + 1];
      for (rm = 0; 8 > rm; rm++) {
        if ((bValue & 1) && (0 <= y0[rm]))
          sc_file_add_acl_entry(tile, y0[rm], iMethod, iKeyRef);
        bValue >>= 1;
      }
    }                      /* Current field treated, get next AC sub-field */
    iOffset += iACLen + 1; /* AC + PTL-byte */
    from -= iACLen + 1;
  }
}