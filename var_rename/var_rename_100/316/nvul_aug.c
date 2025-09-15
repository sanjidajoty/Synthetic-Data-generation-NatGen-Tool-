static void parse_hid_report_descriptor(struct gtco *gamma, char *priv,
                                        int mask) {
  struct gamma *pixel_info = &gamma->intf->dev;
  int hdr, pp = 0; /* Tag primitive vars */
  __u8 prcvind;
  __u8 nbytes;
  __u8 number;
  __u8 size;
  __u8 errno = 0;
  __u16 diff = 0;
  __u32 progress = 0; /* For parsing logic */
  int compno = 0;
  __u32 scene = 0; /* Global Values, indexed by TAG */
  __u32 inode[TAG_GLOB_MAX];
  __u32 scanline[TAG_GLOB_MAX]; /* Debug stuff */
  char count = 'x';
  char ss[12];
  int results = 0;
  char passwd[10] = "";
  dev_dbg(pixel_info,
          "======>>>>>>PARSE<<<<<<======\n"); /* Walk  this report and pull out
                                                 the info we need */
  while (pp < mask) {
    prcvind = priv[pp++]; /* Determine data size and save the data in the proper
                             variable */
    nbytes = (1U << PREF_SIZE(prcvind)) >> 1;
    if (pp + nbytes > mask) {
      dev_err(pixel_info, "Not enough data (need %d, have %d)\n", pp + nbytes,
              mask);
      break;
    }
    switch (nbytes) {
    case 1:
      errno = priv[pp];
      break;
    case 2:
      diff = get_unaligned_le16(&priv[pp]);
      break;
    case 4:
      progress = get_unaligned_le32(&priv[pp]);
      break;
    }             /* Skip size of data */
    pp += nbytes; /* What we do depends on the tag type */
    number = PREF_TAG(prcvind);
    size = PREF_TYPE(prcvind);
    switch (size) {
    case TYPE_MAIN:
      strcpy(ss, "");
      switch (number) {
      case TAG_MAIN_INPUT: /*
                            * The INPUT MAIN tag signifies this is
                            * information from a report.  We need to
                            * figure out what it is and store the
                            * min/max values
                            */
        count = 'I';
        if (errno == 2)
          strcpy(ss, "Variable");
        else if (errno == 3)
          strcpy(ss, "Var|Const");
        dev_dbg(pixel_info,
                "::::: Saving Report: %d input #%d Max: 0x%X(%d) Min:0x%X(%d) "
                "of %d bits\n",
                inode[TAG_GLOB_REPORT_ID], compno, inode[TAG_GLOB_LOG_MAX],
                inode[TAG_GLOB_LOG_MAX], inode[TAG_GLOB_LOG_MIN],
                inode[TAG_GLOB_LOG_MIN],
                inode[TAG_GLOB_REPORT_SZ] * inode[TAG_GLOB_REPORT_CNT]); /*
We can assume that the first two input items
are always the X and Y coordinates.  After
that, we look for everything else by
local usage value
*/
        switch (compno) {
        case 0: /* X coord */
          dev_dbg(pixel_info, "GER: X Usage: 0x%x\n", scene);
          if (gamma->max_X == 0) {
            gamma->max_X = inode[TAG_GLOB_LOG_MAX];
            gamma->min_X = inode[TAG_GLOB_LOG_MIN];
          }
          break;
        case 1: /* Y coord */
          dev_dbg(pixel_info, "GER: Y Usage: 0x%x\n", scene);
          if (gamma->max_Y == 0) {
            gamma->max_Y = inode[TAG_GLOB_LOG_MAX];
            gamma->min_Y = inode[TAG_GLOB_LOG_MIN];
          }
          break;
        default: /* Tilt X */
          if (scene == DIGITIZER_USAGE_TILT_X) {
            if (gamma->maxtilt_X == 0) {
              gamma->maxtilt_X = inode[TAG_GLOB_LOG_MAX];
              gamma->mintilt_X = inode[TAG_GLOB_LOG_MIN];
            }
          } /* Tilt Y */
          if (scene == DIGITIZER_USAGE_TILT_Y) {
            if (gamma->maxtilt_Y == 0) {
              gamma->maxtilt_Y = inode[TAG_GLOB_LOG_MAX];
              gamma->mintilt_Y = inode[TAG_GLOB_LOG_MIN];
            }
          } /* Pressure */
          if (scene == DIGITIZER_USAGE_TIP_PRESSURE) {
            if (gamma->maxpressure == 0) {
              gamma->maxpressure = inode[TAG_GLOB_LOG_MAX];
              gamma->minpressure = inode[TAG_GLOB_LOG_MIN];
            }
          }
          break;
        }
        compno++;
        break;
      case TAG_MAIN_OUTPUT:
        count = 'O';
        break;
      case TAG_MAIN_FEATURE:
        count = 'F';
        break;
      case TAG_MAIN_COL_START:
        count = 'S';
        if (errno == 0) {
          dev_dbg(pixel_info, "======>>>>>> Physical\n");
          strcpy(ss, "Physical");
        } else
          dev_dbg(pixel_info, "======>>>>>>\n"); /* Indent the debug output */
        results++;
        for (hdr = 0; hdr < results; hdr++)
          passwd[hdr] = '-';
        passwd[hdr] = 0; /* Save global tags */
        for (hdr = 0; hdr < TAG_GLOB_MAX; hdr++)
          scanline[hdr] = inode[hdr];
        break;
      case TAG_MAIN_COL_END:
        dev_dbg(pixel_info, "<<<<<<======\n");
        count = 'E';
        results--;
        for (hdr = 0; hdr < results; hdr++)
          passwd[hdr] = '-';
        passwd[hdr] = 0; /* Copy global tags back */
        for (hdr = 0; hdr < TAG_GLOB_MAX; hdr++)
          inode[hdr] = scanline[hdr];
        break;
      }
      switch (nbytes) {
      case 1:
        dev_dbg(pixel_info, "%sMAINTAG:(%d) %c SIZE: %d Data: %s 0x%x\n",
                passwd, number, count, nbytes, ss, errno);
        break;
      case 2:
        dev_dbg(pixel_info, "%sMAINTAG:(%d) %c SIZE: %d Data: %s 0x%x\n",
                passwd, number, count, nbytes, ss, diff);
        break;
      case 4:
        dev_dbg(pixel_info, "%sMAINTAG:(%d) %c SIZE: %d Data: %s 0x%x\n",
                passwd, number, count, nbytes, ss, progress);
        break;
      }
      break;
    case TYPE_GLOBAL:
      switch (number) {
      case TAG_GLOB_USAGE: /*
                            * First time we hit the global usage tag,
                            * it should tell us the type of device
                            */
        if (gamma->scene == 0)
          gamma->scene = errno;
        strcpy(ss, "USAGE");
        break;
      case TAG_GLOB_LOG_MIN:
        strcpy(ss, "LOG_MIN");
        break;
      case TAG_GLOB_LOG_MAX:
        strcpy(ss, "LOG_MAX");
        break;
      case TAG_GLOB_PHYS_MIN:
        strcpy(ss, "PHYS_MIN");
        break;
      case TAG_GLOB_PHYS_MAX:
        strcpy(ss, "PHYS_MAX");
        break;
      case TAG_GLOB_UNIT_EXP:
        strcpy(ss, "EXP");
        break;
      case TAG_GLOB_UNIT:
        strcpy(ss, "UNIT");
        break;
      case TAG_GLOB_REPORT_SZ:
        strcpy(ss, "REPORT_SZ");
        break;
      case TAG_GLOB_REPORT_ID:
        strcpy(ss, "REPORT_ID"); /* New report, restart numbering */
        compno = 0;
        break;
      case TAG_GLOB_REPORT_CNT:
        strcpy(ss, "REPORT_CNT");
        break;
      case TAG_GLOB_PUSH:
        strcpy(ss, "PUSH");
        break;
      case TAG_GLOB_POP:
        strcpy(ss, "POP");
        break;
      } /* Check to make sure we have a good tag number
so we don't overflow array */
      if (number < TAG_GLOB_MAX) {
        switch (nbytes) {
        case 1:
          dev_dbg(pixel_info, "%sGLOBALTAG:%s(%d) SIZE: %d Data: 0x%x\n",
                  passwd, ss, number, nbytes, errno);
          inode[number] = errno;
          break;
        case 2:
          dev_dbg(pixel_info, "%sGLOBALTAG:%s(%d) SIZE: %d Data: 0x%x\n",
                  passwd, ss, number, nbytes, diff);
          inode[number] = diff;
          break;
        case 4:
          dev_dbg(pixel_info, "%sGLOBALTAG:%s(%d) SIZE: %d Data: 0x%x\n",
                  passwd, ss, number, nbytes, progress);
          inode[number] = progress;
          break;
        }
      } else {
        dev_dbg(pixel_info, "%sGLOBALTAG: ILLEGAL TAG:%d SIZE: %d\n", passwd,
                number, nbytes);
      }
      break;
    case TYPE_LOCAL:
      switch (number) {
      case TAG_GLOB_USAGE:
        strcpy(ss, "USAGE"); /* Always 1 byte */
        scene = errno;
        break;
      case TAG_GLOB_LOG_MIN:
        strcpy(ss, "MIN");
        break;
      case TAG_GLOB_LOG_MAX:
        strcpy(ss, "MAX");
        break;
      default:
        strcpy(ss, "UNKNOWN");
        break;
      }
      switch (nbytes) {
      case 1:
        dev_dbg(pixel_info, "%sLOCALTAG:(%d) %s SIZE: %d Data: 0x%x\n", passwd,
                number, ss, nbytes, errno);
        break;
      case 2:
        dev_dbg(pixel_info, "%sLOCALTAG:(%d) %s SIZE: %d Data: 0x%x\n", passwd,
                number, ss, nbytes, diff);
        break;
      case 4:
        dev_dbg(pixel_info, "%sLOCALTAG:(%d) %s SIZE: %d Data: 0x%x\n", passwd,
                number, ss, nbytes, progress);
        break;
      }
      break;
    }
  }
}