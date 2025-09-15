static void parse_hid_report_descriptor(struct gtco *bp, char *__user,
                                        int priv) {
  struct bp *palette = &bp->intf->dev;
  int top, inode = 0; /* Tag primitive vars */
  __u8 tid;
  __u8 token;
  __u8 result;
  __u8 next_in;
  __u8 bytes = 0;
  __u16 count = 0;
  __u32 mask = 0; /* For parsing logic */
  int argv = 0;
  __u32 tv_usec = 0; /* Global Values, indexed by TAG */
  __u32 method[TAG_GLOB_MAX];
  __u32 std[TAG_GLOB_MAX]; /* Debug stuff */
  char col = 'x';
  char tiff[12];
  int image = 0;
  char p[10] = "";
  dev_dbg(palette,
          "======>>>>>>PARSE<<<<<<======\n"); /* Walk  this report and pull out
                                                 the info we need */
  while (inode < priv) {
    tid = __user[inode]; /* Skip over prefix */
    inode++; /* Determine data size and save the data in the proper variable */
    token = PREF_SIZE(tid);
    switch (token) {
    case 1:
      bytes = __user[inode];
      break;
    case 2:
      count = get_unaligned_le16(&__user[inode]);
      break;
    case 3:
      token = 4;
      mask = get_unaligned_le32(&__user[inode]);
      break;
    }               /* Skip size of data */
    inode += token; /* What we do depends on the tag type */
    result = PREF_TAG(tid);
    next_in = PREF_TYPE(tid);
    switch (next_in) {
    case TYPE_MAIN:
      strcpy(tiff, "");
      switch (result) {
      case TAG_MAIN_INPUT: /*
                            * The INPUT MAIN tag signifies this is
                            * information from a report.  We need to
                            * figure out what it is and store the
                            * min/max values
                            */
        col = 'I';
        if (bytes == 2)
          strcpy(tiff, "Variable");
        else if (bytes == 3)
          strcpy(tiff, "Var|Const");
        dev_dbg(palette,
                "::::: Saving Report: %d input #%d Max: 0x%X(%d) Min:0x%X(%d) "
                "of %d bits\n",
                method[TAG_GLOB_REPORT_ID], argv, method[TAG_GLOB_LOG_MAX],
                method[TAG_GLOB_LOG_MAX], method[TAG_GLOB_LOG_MIN],
                method[TAG_GLOB_LOG_MIN],
                method[TAG_GLOB_REPORT_SZ] * method[TAG_GLOB_REPORT_CNT]); /*
We can assume that the first two input items
are always the X and Y coordinates.  After
that, we look for everything else by
local usage value
*/
        switch (argv) {
        case 0: /* X coord */
          dev_dbg(palette, "GER: X Usage: 0x%x\n", tv_usec);
          if (bp->max_X == 0) {
            bp->max_X = method[TAG_GLOB_LOG_MAX];
            bp->min_X = method[TAG_GLOB_LOG_MIN];
          }
          break;
        case 1: /* Y coord */
          dev_dbg(palette, "GER: Y Usage: 0x%x\n", tv_usec);
          if (bp->max_Y == 0) {
            bp->max_Y = method[TAG_GLOB_LOG_MAX];
            bp->min_Y = method[TAG_GLOB_LOG_MIN];
          }
          break;
        default: /* Tilt X */
          if (tv_usec == DIGITIZER_USAGE_TILT_X) {
            if (bp->maxtilt_X == 0) {
              bp->maxtilt_X = method[TAG_GLOB_LOG_MAX];
              bp->mintilt_X = method[TAG_GLOB_LOG_MIN];
            }
          } /* Tilt Y */
          if (tv_usec == DIGITIZER_USAGE_TILT_Y) {
            if (bp->maxtilt_Y == 0) {
              bp->maxtilt_Y = method[TAG_GLOB_LOG_MAX];
              bp->mintilt_Y = method[TAG_GLOB_LOG_MIN];
            }
          } /* Pressure */
          if (tv_usec == DIGITIZER_USAGE_TIP_PRESSURE) {
            if (bp->maxpressure == 0) {
              bp->maxpressure = method[TAG_GLOB_LOG_MAX];
              bp->minpressure = method[TAG_GLOB_LOG_MIN];
            }
          }
          break;
        }
        argv++;
        break;
      case TAG_MAIN_OUTPUT:
        col = 'O';
        break;
      case TAG_MAIN_FEATURE:
        col = 'F';
        break;
      case TAG_MAIN_COL_START:
        col = 'S';
        if (bytes == 0) {
          dev_dbg(palette, "======>>>>>> Physical\n");
          strcpy(tiff, "Physical");
        } else
          dev_dbg(palette, "======>>>>>>\n"); /* Indent the debug output */
        image++;
        for (top = 0; top < image; top++)
          p[top] = '-';
        p[top] = 0; /* Save global tags */
        for (top = 0; top < TAG_GLOB_MAX; top++)
          std[top] = method[top];
        break;
      case TAG_MAIN_COL_END:
        dev_dbg(palette, "<<<<<<======\n");
        col = 'E';
        image--;
        for (top = 0; top < image; top++)
          p[top] = '-';
        p[top] = 0; /* Copy global tags back */
        for (top = 0; top < TAG_GLOB_MAX; top++)
          method[top] = std[top];
        break;
      }
      switch (token) {
      case 1:
        dev_dbg(palette, "%sMAINTAG:(%d) %c SIZE: %d Data: %s 0x%x\n", p,
                result, col, token, tiff, bytes);
        break;
      case 2:
        dev_dbg(palette, "%sMAINTAG:(%d) %c SIZE: %d Data: %s 0x%x\n", p,
                result, col, token, tiff, count);
        break;
      case 4:
        dev_dbg(palette, "%sMAINTAG:(%d) %c SIZE: %d Data: %s 0x%x\n", p,
                result, col, token, tiff, mask);
        break;
      }
      break;
    case TYPE_GLOBAL:
      switch (result) {
      case TAG_GLOB_USAGE: /*
                            * First time we hit the global usage tag,
                            * it should tell us the type of device
                            */
        if (bp->tv_usec == 0)
          bp->tv_usec = bytes;
        strcpy(tiff, "USAGE");
        break;
      case TAG_GLOB_LOG_MIN:
        strcpy(tiff, "LOG_MIN");
        break;
      case TAG_GLOB_LOG_MAX:
        strcpy(tiff, "LOG_MAX");
        break;
      case TAG_GLOB_PHYS_MIN:
        strcpy(tiff, "PHYS_MIN");
        break;
      case TAG_GLOB_PHYS_MAX:
        strcpy(tiff, "PHYS_MAX");
        break;
      case TAG_GLOB_UNIT_EXP:
        strcpy(tiff, "EXP");
        break;
      case TAG_GLOB_UNIT:
        strcpy(tiff, "UNIT");
        break;
      case TAG_GLOB_REPORT_SZ:
        strcpy(tiff, "REPORT_SZ");
        break;
      case TAG_GLOB_REPORT_ID:
        strcpy(tiff, "REPORT_ID"); /* New report, restart numbering */
        argv = 0;
        break;
      case TAG_GLOB_REPORT_CNT:
        strcpy(tiff, "REPORT_CNT");
        break;
      case TAG_GLOB_PUSH:
        strcpy(tiff, "PUSH");
        break;
      case TAG_GLOB_POP:
        strcpy(tiff, "POP");
        break;
      } /* Check to make sure we have a good tag number
so we don't overflow array */
      if (result < TAG_GLOB_MAX) {
        switch (token) {
        case 1:
          dev_dbg(palette, "%sGLOBALTAG:%s(%d) SIZE: %d Data: 0x%x\n", p, tiff,
                  result, token, bytes);
          method[result] = bytes;
          break;
        case 2:
          dev_dbg(palette, "%sGLOBALTAG:%s(%d) SIZE: %d Data: 0x%x\n", p, tiff,
                  result, token, count);
          method[result] = count;
          break;
        case 4:
          dev_dbg(palette, "%sGLOBALTAG:%s(%d) SIZE: %d Data: 0x%x\n", p, tiff,
                  result, token, mask);
          method[result] = mask;
          break;
        }
      } else {
        dev_dbg(palette, "%sGLOBALTAG: ILLEGAL TAG:%d SIZE: %d\n", p, result,
                token);
      }
      break;
    case TYPE_LOCAL:
      switch (result) {
      case TAG_GLOB_USAGE:
        strcpy(tiff, "USAGE"); /* Always 1 byte */
        tv_usec = bytes;
        break;
      case TAG_GLOB_LOG_MIN:
        strcpy(tiff, "MIN");
        break;
      case TAG_GLOB_LOG_MAX:
        strcpy(tiff, "MAX");
        break;
      default:
        strcpy(tiff, "UNKNOWN");
        break;
      }
      switch (token) {
      case 1:
        dev_dbg(palette, "%sLOCALTAG:(%d) %s SIZE: %d Data: 0x%x\n", p, result,
                tiff, token, bytes);
        break;
      case 2:
        dev_dbg(palette, "%sLOCALTAG:(%d) %s SIZE: %d Data: 0x%x\n", p, result,
                tiff, token, count);
        break;
      case 4:
        dev_dbg(palette, "%sLOCALTAG:(%d) %s SIZE: %d Data: 0x%x\n", p, result,
                tiff, token, mask);
        break;
      }
      break;
    }
  }
}