static void parse_sec_attr_44(
    sc_file_t *j, const u8 *unknown2,
    size_t len) { /* OpenSc Operation values for each command operation-type */
  const int df_idx[8] = {
      /* byte 1 = OpenSC type of AC Bit0,  byte 2 = OpenSC type of AC Bit1 ...*/
      SC_AC_OP_DELETE,
      SC_AC_OP_CREATE,
      SC_AC_OP_CREATE,
      SC_AC_OP_INVALIDATE,
      SC_AC_OP_REHABILITATE,
      SC_AC_OP_LOCK,
      SC_AC_OP_DELETE,
      -1};
  const int ef_idx[8] = {SC_AC_OP_READ,         SC_AC_OP_UPDATE,
                         SC_AC_OP_WRITE,        SC_AC_OP_INVALIDATE,
                         SC_AC_OP_REHABILITATE, -1,
                         SC_AC_OP_ERASE,        -1};
  const int suffix_len[8] = {/* internal EF used for RSA keys */ SC_AC_OP_READ,
                             SC_AC_OP_ERASE,
                             SC_AC_OP_UPDATE,
                             SC_AC_OP_INVALIDATE,
                             SC_AC_OP_REHABILITATE,
                             -1,
                             SC_AC_OP_ERASE,
                             -1};
  u8 bValue;
  int i;
  int iKeyRef = 0;
  int iMethod;
  int iPinCount;
  int iOffset = 0;
  int iOperation;
  const int *quantum; /* Check all sub-AC definitions within the total AC */
  while (len > 1) {   /* minimum length = 2 */
    size_t iACLen = unknown2[iOffset] & 0x0F;
    if (iACLen > len)
      break;
    iMethod = SC_AC_NONE; /* default no authentication required */
    if (unknown2[iOffset] & 0X80) {
      /* AC in adaptive coding */ /* Evaluates only the command-byte, not the
                                     optional P1/P2/Option bytes */
      size_t iParmLen = 1;        /* command-byte is always present */
      size_t iKeyLen = 0;         /* Encryption key is optional */
      if (unknown2[iOffset] & 0x20)
        iKeyLen++;
      if (unknown2[iOffset + 1] & 0x40)
        iParmLen++;
      if (unknown2[iOffset + 1] & 0x20)
        iParmLen++;
      if (unknown2[iOffset + 1] & 0x10)
        iParmLen++;
      if (unknown2[iOffset + 1] & 0x08)
        iParmLen++; /* Get KeyNumber if available */
      if (iKeyLen) {
        int iSC;
        if (len < 1 + (size_t)iACLen)
          break;
        iSC = unknown2[iOffset + iACLen];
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
      if (iACLen > (1 + iParmLen +
                    iKeyLen)) { /* check via total length if pin is present */
        if (len < 1 + 1 + 1 + (size_t)iParmLen)
          break;
        iKeyRef = unknown2[iOffset + 1 + 1 +
                           iParmLen]; /* PTL + AM-header + parameter-bytes */
        iMethod = SC_AC_CHV;
      } /* Convert SETCOS command to OpenSC command group */
      if (len < 1 + 2)
        break;
      switch (unknown2[iOffset + 2]) {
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
      sc_file_add_acl_entry(j, iOperation, iMethod, iKeyRef);
    } else {
      /* AC in simple coding */
      /* Initial AC is treated as an operational AC */ /* Get specific Cmd
                                                          groups for specified
                                                          file-type */
      switch (j->type) {
      case SC_FILE_TYPE_DF: /* DF */
        quantum = df_idx;
        break;
      case SC_FILE_TYPE_INTERNAL_EF: /* EF for RSA keys */
        quantum = suffix_len;
        break;
      default: /* EF */
        quantum = ef_idx;
        break;
      } /* Encryption key present ? */
      iPinCount = iACLen - 1;
      if (unknown2[iOffset] & 0x20) {
        int iSC;
        if (len < 1 + (size_t)iACLen)
          break;
        iSC = unknown2[iOffset + iACLen];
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
      if (iPinCount > 0) {
        if (len < 1 + 2)
          break;
        iKeyRef = unknown2[iOffset + 2]; /* pin ref */
        iMethod = SC_AC_CHV;
      } /* Add AC for each command-operationType into OpenSc structure */
      bValue = unknown2[iOffset + 1];
      for (i = 0; i < 8; i++) {
        if ((bValue & 1) && (quantum[i] >= 0))
          sc_file_add_acl_entry(j, quantum[i], iMethod, iKeyRef);
        bValue >>= 1;
      }
    }                      /* Current field treated, get next AC sub-field */
    iOffset += iACLen + 1; /* AC + PTL-byte */
    len -= iACLen + 1;
  }
}