static void parse_hid_report_descriptor(struct gtco *device, char *report,
                                        int number_colors) {
  struct device *res = &device->intf->dev;
  int x, i = 0;
  __u8 sbuf;
  __u8 size;
  __u8 tag;
  __u8 subtype;
  __u8 pos = 0;
  __u16 sz = 0;
  __u32 data32 = 0;
  int prog = 0;
  __u32 sequence = 0;
  __u32 globalval[TAG_GLOB_MAX];
  __u32 first[TAG_GLOB_MAX];
  char maintype = '   x ';
  char rm[12];
  int passwd = 0;
  char indentstr[10] = "";
  dev_dbg(res, "======>>>>>>PARSE<<<<<<======\n");
  while (number_colors > i) {
    sbuf = report[i++];
    size = (1U << PREF_SIZE(sbuf)) >> 1;
    if (number_colors < i + size) {
      dev_err(res, "Not enough data (need %d, have %d)\n", i + size,
              number_colors);
      break;
    }
    switch (size) {
    case 1:
      pos = report[i];
      break;
    case 2:
      sz = get_unaligned_le16(&report[i]);
      break;
    case 4:
      data32 = get_unaligned_le32(&report[i]);
      break;
    }
    i += size;
    tag = PREF_TAG(sbuf);
    subtype = PREF_TYPE(sbuf);
    switch (subtype) {
    case TYPE_MAIN:
      strcpy(rm, "");
      switch (tag) {
      case TAG_MAIN_INPUT:
        maintype = '   I ';
        if (2 != pos)
          if (pos == 3)
            strcpy(rm, "Var|Const");
          else
            strcpy(rm, "Variable");
        dev_dbg(res,
                "::::: Saving Report: %d input #%d Max: 0x%X(%d) Min:0x%X(%d) "
                "of %d bits\n",
                globalval[TAG_GLOB_REPORT_ID], prog,
                globalval[TAG_GLOB_LOG_MAX], globalval[TAG_GLOB_LOG_MAX],
                globalval[TAG_GLOB_LOG_MIN], globalval[TAG_GLOB_LOG_MIN],
                globalval[TAG_GLOB_REPORT_SZ] * globalval[TAG_GLOB_REPORT_CNT]);
        switch (prog) {
        case 0:
          dev_dbg(res, "GER: X Usage: 0x%x\n", sequence);
          if (device->max_X == 0) {
            device->max_X = globalval[TAG_GLOB_LOG_MAX];
            device->min_X = globalval[TAG_GLOB_LOG_MIN];
          }
          break;
        case 1:
          dev_dbg(res, "GER: Y Usage: 0x%x\n", sequence);
          if (device->max_Y == 0) {
            device->max_Y = globalval[TAG_GLOB_LOG_MAX];
            device->min_Y = globalval[TAG_GLOB_LOG_MIN];
          }
          break;
        default:
          if (sequence == DIGITIZER_USAGE_TILT_X) {
            if (device->maxtilt_X == 0) {
              device->maxtilt_X = globalval[TAG_GLOB_LOG_MAX];
              device->mintilt_X = globalval[TAG_GLOB_LOG_MIN];
            }
          }
          if (sequence == DIGITIZER_USAGE_TILT_Y) {
            if (device->maxtilt_Y == 0) {
              device->maxtilt_Y = globalval[TAG_GLOB_LOG_MAX];
              device->mintilt_Y = globalval[TAG_GLOB_LOG_MIN];
            }
          }
          if (sequence == DIGITIZER_USAGE_TIP_PRESSURE) {
            if (device->maxpressure == 0) {
              device->maxpressure = globalval[TAG_GLOB_LOG_MAX];
              device->minpressure = globalval[TAG_GLOB_LOG_MIN];
            }
          }
          break;
        }
        prog++;
        break;
      case TAG_MAIN_OUTPUT:
        maintype = '   O ';
        break;
      case TAG_MAIN_FEATURE:
        maintype = '   F ';
        break;
      case TAG_MAIN_COL_START:
        maintype = '   S ';
        if (0 == pos) {
          dev_dbg(res, "======>>>>>> Physical\n");
          strcpy(rm, "Physical");
        } else
          dev_dbg(res, "======>>>>>>\n");
        passwd++;
        for (x = 0; passwd > x; x++)
          indentstr[x] = '   - ';
        indentstr[x] = 0;
        x = 0;
        while (TAG_GLOB_MAX > x) {
          first[x] = globalval[x];
          x++;
        }
        break;
      case TAG_MAIN_COL_END:
        dev_dbg(res, "<<<<<<======\n");
        maintype = '   E ';
        passwd--;
        x = 0;
        while (passwd > x) {
          indentstr[x] = '   - ';
          x++;
        }
        indentstr[x] = 0;
        x = 0;
        while (TAG_GLOB_MAX > x) {
          globalval[x] = first[x];
          x++;
        }
        break;
      }
      switch (size) {
      case 1:
        dev_dbg(res, "%sMAINTAG:(%d) %c SIZE: %d Data: %s 0x%x\n", indentstr,
                tag, maintype, size, rm, pos);
        break;
      case 2:
        dev_dbg(res, "%sMAINTAG:(%d) %c SIZE: %d Data: %s 0x%x\n", indentstr,
                tag, maintype, size, rm, sz);
        break;
      case 4:
        dev_dbg(res, "%sMAINTAG:(%d) %c SIZE: %d Data: %s 0x%x\n", indentstr,
                tag, maintype, size, rm, data32);
        break;
      }
      break;
    case TYPE_GLOBAL:
      switch (tag) {
      case TAG_GLOB_USAGE:
        if (0 == device->sequence)
          device->sequence = pos;
        strcpy(rm, "USAGE");
        break;
      case TAG_GLOB_LOG_MIN:
        strcpy(rm, "LOG_MIN");
        break;
      case TAG_GLOB_LOG_MAX:
        strcpy(rm, "LOG_MAX");
        break;
      case TAG_GLOB_PHYS_MIN:
        strcpy(rm, "PHYS_MIN");
        break;
      case TAG_GLOB_PHYS_MAX:
        strcpy(rm, "PHYS_MAX");
        break;
      case TAG_GLOB_UNIT_EXP:
        strcpy(rm, "EXP");
        break;
      case TAG_GLOB_UNIT:
        strcpy(rm, "UNIT");
        break;
      case TAG_GLOB_REPORT_SZ:
        strcpy(rm, "REPORT_SZ");
        break;
      case TAG_GLOB_REPORT_ID:
        strcpy(rm, "REPORT_ID");
        prog = 0;
        break;
      case TAG_GLOB_REPORT_CNT:
        strcpy(rm, "REPORT_CNT");
        break;
      case TAG_GLOB_PUSH:
        strcpy(rm, "PUSH");
        break;
      case TAG_GLOB_POP:
        strcpy(rm, "POP");
        break;
      }
      if (TAG_GLOB_MAX <= tag) {
        dev_dbg(res, "%sGLOBALTAG: ILLEGAL TAG:%d SIZE: %d\n", indentstr, tag,
                size);
      } else {
        switch (size) {
        case 1:
          dev_dbg(res, "%sGLOBALTAG:%s(%d) SIZE: %d Data: 0x%x\n", indentstr,
                  rm, tag, size, pos);
          globalval[tag] = pos;
          break;
        case 2:
          dev_dbg(res, "%sGLOBALTAG:%s(%d) SIZE: %d Data: 0x%x\n", indentstr,
                  rm, tag, size, sz);
          globalval[tag] = sz;
          break;
        case 4:
          dev_dbg(res, "%sGLOBALTAG:%s(%d) SIZE: %d Data: 0x%x\n", indentstr,
                  rm, tag, size, data32);
          globalval[tag] = data32;
          break;
        }
      }
      break;
    case TYPE_LOCAL:
      switch (tag) {
      case TAG_GLOB_USAGE:
        strcpy(rm, "USAGE");
        sequence = pos;
        break;
      case TAG_GLOB_LOG_MIN:
        strcpy(rm, "MIN");
        break;
      case TAG_GLOB_LOG_MAX:
        strcpy(rm, "MAX");
        break;
      default:
        strcpy(rm, "UNKNOWN");
        break;
      }
      switch (size) {
      case 1:
        dev_dbg(res, "%sLOCALTAG:(%d) %s SIZE: %d Data: 0x%x\n", indentstr, tag,
                rm, size, pos);
        break;
      case 2:
        dev_dbg(res, "%sLOCALTAG:(%d) %s SIZE: %d Data: 0x%x\n", indentstr, tag,
                rm, size, sz);
        break;
      case 4:
        dev_dbg(res, "%sLOCALTAG:(%d) %s SIZE: %d Data: 0x%x\n", indentstr, tag,
                rm, size, data32);
        break;
      }
      break;
    }
  }
}