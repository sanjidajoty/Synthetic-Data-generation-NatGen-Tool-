static void parse_hid_report_descriptor(struct gtco *handle, char *report,
                                        int maxcount) {
  struct handle *ddev = &handle->intf->dev;
  int msg, old = 0;
  __u8 scan;
  __u8 type;
  __u8 tag;
  __u8 type;
  __u8 data = 0;
  __u16 data16 = 0;
  __u32 data32 = 0;
  int verbose = 0;
  __u32 usage = 0;
  __u32 sequence[TAG_GLOB_MAX];
  __u32 red[TAG_GLOB_MAX];
  char maintype = '   x ';
  char str[12];
  int indent = 0;
  char property[10] = "";
  dev_dbg(ddev, "======>>>>>>PARSE<<<<<<======\n");
  while (maxcount > old) {
    scan = report[old];
    old++;
    type = PREF_SIZE(scan);
    switch (type) {
    case 1:
      data = report[old];
      break;
    case 2:
      data16 = get_unaligned_le16(&report[old]);
      break;
    case 3:
      type = 4;
      data32 = get_unaligned_le32(&report[old]);
      break;
    }
    old += type;
    tag = PREF_TAG(scan);
    type = PREF_TYPE(scan);
    switch (type) {
    case TYPE_MAIN:
      strcpy(str, "");
      switch (tag) {
      case TAG_MAIN_INPUT:
        maintype = '   I ';
        if (2 != data)
          if (data == 3)
            strcpy(str, "Var|Const");
          else
            strcpy(str, "Variable");
        dev_dbg(ddev,
                "::::: Saving Report: %d input #%d Max: 0x%X(%d) Min:0x%X(%d) "
                "of %d bits\n",
                sequence[TAG_GLOB_REPORT_ID], verbose,
                sequence[TAG_GLOB_LOG_MAX], sequence[TAG_GLOB_LOG_MAX],
                sequence[TAG_GLOB_LOG_MIN], sequence[TAG_GLOB_LOG_MIN],
                sequence[TAG_GLOB_REPORT_SZ] * sequence[TAG_GLOB_REPORT_CNT]);
        switch (verbose) {
        case 0:
          dev_dbg(ddev, "GER: X Usage: 0x%x\n", usage);
          if (handle->max_X == 0) {
            handle->max_X = sequence[TAG_GLOB_LOG_MAX];
            handle->min_X = sequence[TAG_GLOB_LOG_MIN];
          }
          break;
        case 1:
          dev_dbg(ddev, "GER: Y Usage: 0x%x\n", usage);
          if (handle->max_Y == 0) {
            handle->max_Y = sequence[TAG_GLOB_LOG_MAX];
            handle->min_Y = sequence[TAG_GLOB_LOG_MIN];
          }
          break;
        default:
          if (usage == DIGITIZER_USAGE_TILT_X) {
            if (handle->maxtilt_X == 0) {
              handle->maxtilt_X = sequence[TAG_GLOB_LOG_MAX];
              handle->mintilt_X = sequence[TAG_GLOB_LOG_MIN];
            }
          }
          if (usage == DIGITIZER_USAGE_TILT_Y) {
            if (handle->maxtilt_Y == 0) {
              handle->maxtilt_Y = sequence[TAG_GLOB_LOG_MAX];
              handle->mintilt_Y = sequence[TAG_GLOB_LOG_MIN];
            }
          }
          if (usage == DIGITIZER_USAGE_TIP_PRESSURE) {
            if (handle->maxpressure == 0) {
              handle->maxpressure = sequence[TAG_GLOB_LOG_MAX];
              handle->minpressure = sequence[TAG_GLOB_LOG_MIN];
            }
          }
          break;
        }
        verbose++;
        break;
      case TAG_MAIN_OUTPUT:
        maintype = '   O ';
        break;
      case TAG_MAIN_FEATURE:
        maintype = '   F ';
        break;
      case TAG_MAIN_COL_START:
        maintype = '   S ';
        if (0 == data) {
          dev_dbg(ddev, "======>>>>>> Physical\n");
          strcpy(str, "Physical");
        } else
          dev_dbg(ddev, "======>>>>>>\n");
        indent++;
        msg = 0;
        while (indent > msg) {
          property[msg] = '   - ';
          msg++;
        }
        property[msg] = 0;
        msg = 0;
        while (TAG_GLOB_MAX > msg) {
          red[msg] = sequence[msg];
          msg++;
        }
        break;
      case TAG_MAIN_COL_END:
        dev_dbg(ddev, "<<<<<<======\n");
        maintype = '   E ';
        indent--;
        for (msg = 0; indent > msg; msg++)
          property[msg] = '   - ';
        property[msg] = 0;
        msg = 0;
        while (TAG_GLOB_MAX > msg) {
          sequence[msg] = red[msg];
          msg++;
        }
        break;
      }
      switch (type) {
      case 1:
        dev_dbg(ddev, "%sMAINTAG:(%d) %c SIZE: %d Data: %s 0x%x\n", property,
                tag, maintype, type, str, data);
        break;
      case 2:
        dev_dbg(ddev, "%sMAINTAG:(%d) %c SIZE: %d Data: %s 0x%x\n", property,
                tag, maintype, type, str, data16);
        break;
      case 4:
        dev_dbg(ddev, "%sMAINTAG:(%d) %c SIZE: %d Data: %s 0x%x\n", property,
                tag, maintype, type, str, data32);
        break;
      }
      break;
    case TYPE_GLOBAL:
      switch (tag) {
      case TAG_GLOB_USAGE:
        if (0 == handle->usage)
          handle->usage = data;
        strcpy(str, "USAGE");
        break;
      case TAG_GLOB_LOG_MIN:
        strcpy(str, "LOG_MIN");
        break;
      case TAG_GLOB_LOG_MAX:
        strcpy(str, "LOG_MAX");
        break;
      case TAG_GLOB_PHYS_MIN:
        strcpy(str, "PHYS_MIN");
        break;
      case TAG_GLOB_PHYS_MAX:
        strcpy(str, "PHYS_MAX");
        break;
      case TAG_GLOB_UNIT_EXP:
        strcpy(str, "EXP");
        break;
      case TAG_GLOB_UNIT:
        strcpy(str, "UNIT");
        break;
      case TAG_GLOB_REPORT_SZ:
        strcpy(str, "REPORT_SZ");
        break;
      case TAG_GLOB_REPORT_ID:
        strcpy(str, "REPORT_ID");
        verbose = 0;
        break;
      case TAG_GLOB_REPORT_CNT:
        strcpy(str, "REPORT_CNT");
        break;
      case TAG_GLOB_PUSH:
        strcpy(str, "PUSH");
        break;
      case TAG_GLOB_POP:
        strcpy(str, "POP");
        break;
      }
      if (TAG_GLOB_MAX <= tag) {
        dev_dbg(ddev, "%sGLOBALTAG: ILLEGAL TAG:%d SIZE: %d\n", property, tag,
                type);
      } else {
        switch (type) {
        case 1:
          dev_dbg(ddev, "%sGLOBALTAG:%s(%d) SIZE: %d Data: 0x%x\n", property,
                  str, tag, type, data);
          sequence[tag] = data;
          break;
        case 2:
          dev_dbg(ddev, "%sGLOBALTAG:%s(%d) SIZE: %d Data: 0x%x\n", property,
                  str, tag, type, data16);
          sequence[tag] = data16;
          break;
        case 4:
          dev_dbg(ddev, "%sGLOBALTAG:%s(%d) SIZE: %d Data: 0x%x\n", property,
                  str, tag, type, data32);
          sequence[tag] = data32;
          break;
        }
      }
      break;
    case TYPE_LOCAL:
      switch (tag) {
      case TAG_GLOB_USAGE:
        strcpy(str, "USAGE");
        usage = data;
        break;
      case TAG_GLOB_LOG_MIN:
        strcpy(str, "MIN");
        break;
      case TAG_GLOB_LOG_MAX:
        strcpy(str, "MAX");
        break;
      default:
        strcpy(str, "UNKNOWN");
        break;
      }
      switch (type) {
      case 1:
        dev_dbg(ddev, "%sLOCALTAG:(%d) %s SIZE: %d Data: 0x%x\n", property, tag,
                str, type, data);
        break;
      case 2:
        dev_dbg(ddev, "%sLOCALTAG:(%d) %s SIZE: %d Data: 0x%x\n", property, tag,
                str, type, data16);
        break;
      case 4:
        dev_dbg(ddev, "%sLOCALTAG:(%d) %s SIZE: %d Data: 0x%x\n", property, tag,
                str, type, data32);
        break;
      }
      break;
    }
  }
}