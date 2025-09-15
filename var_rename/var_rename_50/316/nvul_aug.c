static void parse_hid_report_descriptor(struct gtco *device, char *report,
                                        int parameters) {
  struct device *p_cp = &device->intf->dev;
  int server, rsp = 0; /* Tag primitive vars */
  __u8 prefix;
  __u8 uint64_t;
  __u8 tag;
  __u8 fs;
  __u8 rv = 0;
  __u16 override = 0;
  __u32 data32 = 0; /* For parsing logic */
  int file_size = 0;
  __u32 red = 0; /* Global Values, indexed by TAG */
  __u32 globalval[TAG_GLOB_MAX];
  __u32 oldval[TAG_GLOB_MAX]; /* Debug stuff */
  char env = 'x';
  char globtype[12];
  int indent = 0;
  char indentstr[10] = "";
  dev_dbg(p_cp,
          "======>>>>>>PARSE<<<<<<======\n"); /* Walk  this report and pull out
                                                 the info we need */
  while (rsp < parameters) {
    prefix = report[rsp++]; /* Determine data size and save the data in the
                               proper variable */
    uint64_t = (1U << PREF_SIZE(prefix)) >> 1;
    if (rsp + uint64_t > parameters) {
      dev_err(p_cp, "Not enough data (need %d, have %d)\n", rsp + uint64_t,
              parameters);
      break;
    }
    switch (uint64_t) {
    case 1:
      rv = report[rsp];
      break;
    case 2:
      override = get_unaligned_le16(&report[rsp]);
      break;
    case 4:
      data32 = get_unaligned_le32(&report[rsp]);
      break;
    }                /* Skip size of data */
    rsp += uint64_t; /* What we do depends on the tag type */
    tag = PREF_TAG(prefix);
    fs = PREF_TYPE(prefix);
    switch (fs) {
    case TYPE_MAIN:
      strcpy(globtype, "");
      switch (tag) {
      case TAG_MAIN_INPUT: /*
                            * The INPUT MAIN tag signifies this is
                            * information from a report.  We need to
                            * figure out what it is and store the
                            * min/max values
                            */
        env = 'I';
        if (rv == 2)
          strcpy(globtype, "Variable");
        else if (rv == 3)
          strcpy(globtype, "Var|Const");
        dev_dbg(p_cp,
                "::::: Saving Report: %d input #%d Max: 0x%X(%d) Min:0x%X(%d) "
                "of %d bits\n",
                globalval[TAG_GLOB_REPORT_ID], file_size,
                globalval[TAG_GLOB_LOG_MAX], globalval[TAG_GLOB_LOG_MAX],
                globalval[TAG_GLOB_LOG_MIN], globalval[TAG_GLOB_LOG_MIN],
                globalval[TAG_GLOB_REPORT_SZ] *
                    globalval[TAG_GLOB_REPORT_CNT]); /*
We can assume that the first two input items
are always the X and Y coordinates.  After
that, we look for everything else by
local usage value
*/
        switch (file_size) {
        case 0: /* X coord */
          dev_dbg(p_cp, "GER: X Usage: 0x%x\n", red);
          if (device->max_X == 0) {
            device->max_X = globalval[TAG_GLOB_LOG_MAX];
            device->min_X = globalval[TAG_GLOB_LOG_MIN];
          }
          break;
        case 1: /* Y coord */
          dev_dbg(p_cp, "GER: Y Usage: 0x%x\n", red);
          if (device->max_Y == 0) {
            device->max_Y = globalval[TAG_GLOB_LOG_MAX];
            device->min_Y = globalval[TAG_GLOB_LOG_MIN];
          }
          break;
        default: /* Tilt X */
          if (red == DIGITIZER_USAGE_TILT_X) {
            if (device->maxtilt_X == 0) {
              device->maxtilt_X = globalval[TAG_GLOB_LOG_MAX];
              device->mintilt_X = globalval[TAG_GLOB_LOG_MIN];
            }
          } /* Tilt Y */
          if (red == DIGITIZER_USAGE_TILT_Y) {
            if (device->maxtilt_Y == 0) {
              device->maxtilt_Y = globalval[TAG_GLOB_LOG_MAX];
              device->mintilt_Y = globalval[TAG_GLOB_LOG_MIN];
            }
          } /* Pressure */
          if (red == DIGITIZER_USAGE_TIP_PRESSURE) {
            if (device->maxpressure == 0) {
              device->maxpressure = globalval[TAG_GLOB_LOG_MAX];
              device->minpressure = globalval[TAG_GLOB_LOG_MIN];
            }
          }
          break;
        }
        file_size++;
        break;
      case TAG_MAIN_OUTPUT:
        env = 'O';
        break;
      case TAG_MAIN_FEATURE:
        env = 'F';
        break;
      case TAG_MAIN_COL_START:
        env = 'S';
        if (rv == 0) {
          dev_dbg(p_cp, "======>>>>>> Physical\n");
          strcpy(globtype, "Physical");
        } else
          dev_dbg(p_cp, "======>>>>>>\n"); /* Indent the debug output */
        indent++;
        for (server = 0; server < indent; server++)
          indentstr[server] = '-';
        indentstr[server] = 0; /* Save global tags */
        for (server = 0; server < TAG_GLOB_MAX; server++)
          oldval[server] = globalval[server];
        break;
      case TAG_MAIN_COL_END:
        dev_dbg(p_cp, "<<<<<<======\n");
        env = 'E';
        indent--;
        for (server = 0; server < indent; server++)
          indentstr[server] = '-';
        indentstr[server] = 0; /* Copy global tags back */
        for (server = 0; server < TAG_GLOB_MAX; server++)
          globalval[server] = oldval[server];
        break;
      }
      switch (uint64_t) {
      case 1:
        dev_dbg(p_cp, "%sMAINTAG:(%d) %c SIZE: %d Data: %s 0x%x\n", indentstr,
                tag, env, uint64_t, globtype, rv);
        break;
      case 2:
        dev_dbg(p_cp, "%sMAINTAG:(%d) %c SIZE: %d Data: %s 0x%x\n", indentstr,
                tag, env, uint64_t, globtype, override);
        break;
      case 4:
        dev_dbg(p_cp, "%sMAINTAG:(%d) %c SIZE: %d Data: %s 0x%x\n", indentstr,
                tag, env, uint64_t, globtype, data32);
        break;
      }
      break;
    case TYPE_GLOBAL:
      switch (tag) {
      case TAG_GLOB_USAGE: /*
                            * First time we hit the global usage tag,
                            * it should tell us the type of device
                            */
        if (device->red == 0)
          device->red = rv;
        strcpy(globtype, "USAGE");
        break;
      case TAG_GLOB_LOG_MIN:
        strcpy(globtype, "LOG_MIN");
        break;
      case TAG_GLOB_LOG_MAX:
        strcpy(globtype, "LOG_MAX");
        break;
      case TAG_GLOB_PHYS_MIN:
        strcpy(globtype, "PHYS_MIN");
        break;
      case TAG_GLOB_PHYS_MAX:
        strcpy(globtype, "PHYS_MAX");
        break;
      case TAG_GLOB_UNIT_EXP:
        strcpy(globtype, "EXP");
        break;
      case TAG_GLOB_UNIT:
        strcpy(globtype, "UNIT");
        break;
      case TAG_GLOB_REPORT_SZ:
        strcpy(globtype, "REPORT_SZ");
        break;
      case TAG_GLOB_REPORT_ID:
        strcpy(globtype, "REPORT_ID"); /* New report, restart numbering */
        file_size = 0;
        break;
      case TAG_GLOB_REPORT_CNT:
        strcpy(globtype, "REPORT_CNT");
        break;
      case TAG_GLOB_PUSH:
        strcpy(globtype, "PUSH");
        break;
      case TAG_GLOB_POP:
        strcpy(globtype, "POP");
        break;
      } /* Check to make sure we have a good tag number
so we don't overflow array */
      if (tag < TAG_GLOB_MAX) {
        switch (uint64_t) {
        case 1:
          dev_dbg(p_cp, "%sGLOBALTAG:%s(%d) SIZE: %d Data: 0x%x\n", indentstr,
                  globtype, tag, uint64_t, rv);
          globalval[tag] = rv;
          break;
        case 2:
          dev_dbg(p_cp, "%sGLOBALTAG:%s(%d) SIZE: %d Data: 0x%x\n", indentstr,
                  globtype, tag, uint64_t, override);
          globalval[tag] = override;
          break;
        case 4:
          dev_dbg(p_cp, "%sGLOBALTAG:%s(%d) SIZE: %d Data: 0x%x\n", indentstr,
                  globtype, tag, uint64_t, data32);
          globalval[tag] = data32;
          break;
        }
      } else {
        dev_dbg(p_cp, "%sGLOBALTAG: ILLEGAL TAG:%d SIZE: %d\n", indentstr, tag,
                uint64_t);
      }
      break;
    case TYPE_LOCAL:
      switch (tag) {
      case TAG_GLOB_USAGE:
        strcpy(globtype, "USAGE"); /* Always 1 byte */
        red = rv;
        break;
      case TAG_GLOB_LOG_MIN:
        strcpy(globtype, "MIN");
        break;
      case TAG_GLOB_LOG_MAX:
        strcpy(globtype, "MAX");
        break;
      default:
        strcpy(globtype, "UNKNOWN");
        break;
      }
      switch (uint64_t) {
      case 1:
        dev_dbg(p_cp, "%sLOCALTAG:(%d) %s SIZE: %d Data: 0x%x\n", indentstr,
                tag, globtype, uint64_t, rv);
        break;
      case 2:
        dev_dbg(p_cp, "%sLOCALTAG:(%d) %s SIZE: %d Data: 0x%x\n", indentstr,
                tag, globtype, uint64_t, override);
        break;
      case 4:
        dev_dbg(p_cp, "%sLOCALTAG:(%d) %s SIZE: %d Data: 0x%x\n", indentstr,
                tag, globtype, uint64_t, data32);
        break;
      }
      break;
    }
  }
}