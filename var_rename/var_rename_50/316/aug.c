static void parse_hid_report_descriptor(struct gtco *device, char *x1,
                                        int length) {
  struct device *repeat = &device->intf->dev;
  int x, columns = 0; /* Tag primitive vars */
  __u8 owner;
  __u8 mode;
  __u8 proto;
  __u8 type;
  __u8 data = 0;
  __u16 data16 = 0;
  __u32 data32 = 0; /* For parsing logic */
  int total_len = 0;
  __u32 in = 0; /* Global Values, indexed by TAG */
  __u32 header[TAG_GLOB_MAX];
  __u32 oldval[TAG_GLOB_MAX]; /* Debug stuff */
  char nb_sections = 'x';
  char globtype[12];
  int indent = 0;
  char len[10] = "";
  dev_dbg(repeat,
          "======>>>>>>PARSE<<<<<<======\n"); /* Walk  this report and pull out
                                                 the info we need */
  while (columns < length) {
    owner = x1[columns]; /* Skip over prefix */
    columns++; /* Determine data size and save the data in the proper variable
                */
    mode = PREF_SIZE(owner);
    switch (mode) {
    case 1:
      data = x1[columns];
      break;
    case 2:
      data16 = get_unaligned_le16(&x1[columns]);
      break;
    case 3:
      mode = 4;
      data32 = get_unaligned_le32(&x1[columns]);
      break;
    }                /* Skip size of data */
    columns += mode; /* What we do depends on the tag type */
    proto = PREF_TAG(owner);
    type = PREF_TYPE(owner);
    switch (type) {
    case TYPE_MAIN:
      strcpy(globtype, "");
      switch (proto) {
      case TAG_MAIN_INPUT: /*
                            * The INPUT MAIN tag signifies this is
                            * information from a report.  We need to
                            * figure out what it is and store the
                            * min/max values
                            */
        nb_sections = 'I';
        if (data == 2)
          strcpy(globtype, "Variable");
        else if (data == 3)
          strcpy(globtype, "Var|Const");
        dev_dbg(repeat,
                "::::: Saving Report: %d input #%d Max: 0x%X(%d) Min:0x%X(%d) "
                "of %d bits\n",
                header[TAG_GLOB_REPORT_ID], total_len, header[TAG_GLOB_LOG_MAX],
                header[TAG_GLOB_LOG_MAX], header[TAG_GLOB_LOG_MIN],
                header[TAG_GLOB_LOG_MIN],
                header[TAG_GLOB_REPORT_SZ] * header[TAG_GLOB_REPORT_CNT]); /*
We can assume that the first two input items
are always the X and Y coordinates.  After
that, we look for everything else by
local usage value
*/
        switch (total_len) {
        case 0: /* X coord */
          dev_dbg(repeat, "GER: X Usage: 0x%x\n", in);
          if (device->max_X == 0) {
            device->max_X = header[TAG_GLOB_LOG_MAX];
            device->min_X = header[TAG_GLOB_LOG_MIN];
          }
          break;
        case 1: /* Y coord */
          dev_dbg(repeat, "GER: Y Usage: 0x%x\n", in);
          if (device->max_Y == 0) {
            device->max_Y = header[TAG_GLOB_LOG_MAX];
            device->min_Y = header[TAG_GLOB_LOG_MIN];
          }
          break;
        default: /* Tilt X */
          if (in == DIGITIZER_USAGE_TILT_X) {
            if (device->maxtilt_X == 0) {
              device->maxtilt_X = header[TAG_GLOB_LOG_MAX];
              device->mintilt_X = header[TAG_GLOB_LOG_MIN];
            }
          } /* Tilt Y */
          if (in == DIGITIZER_USAGE_TILT_Y) {
            if (device->maxtilt_Y == 0) {
              device->maxtilt_Y = header[TAG_GLOB_LOG_MAX];
              device->mintilt_Y = header[TAG_GLOB_LOG_MIN];
            }
          } /* Pressure */
          if (in == DIGITIZER_USAGE_TIP_PRESSURE) {
            if (device->maxpressure == 0) {
              device->maxpressure = header[TAG_GLOB_LOG_MAX];
              device->minpressure = header[TAG_GLOB_LOG_MIN];
            }
          }
          break;
        }
        total_len++;
        break;
      case TAG_MAIN_OUTPUT:
        nb_sections = 'O';
        break;
      case TAG_MAIN_FEATURE:
        nb_sections = 'F';
        break;
      case TAG_MAIN_COL_START:
        nb_sections = 'S';
        if (data == 0) {
          dev_dbg(repeat, "======>>>>>> Physical\n");
          strcpy(globtype, "Physical");
        } else
          dev_dbg(repeat, "======>>>>>>\n"); /* Indent the debug output */
        indent++;
        for (x = 0; x < indent; x++)
          len[x] = '-';
        len[x] = 0; /* Save global tags */
        for (x = 0; x < TAG_GLOB_MAX; x++)
          oldval[x] = header[x];
        break;
      case TAG_MAIN_COL_END:
        dev_dbg(repeat, "<<<<<<======\n");
        nb_sections = 'E';
        indent--;
        for (x = 0; x < indent; x++)
          len[x] = '-';
        len[x] = 0; /* Copy global tags back */
        for (x = 0; x < TAG_GLOB_MAX; x++)
          header[x] = oldval[x];
        break;
      }
      switch (mode) {
      case 1:
        dev_dbg(repeat, "%sMAINTAG:(%d) %c SIZE: %d Data: %s 0x%x\n", len,
                proto, nb_sections, mode, globtype, data);
        break;
      case 2:
        dev_dbg(repeat, "%sMAINTAG:(%d) %c SIZE: %d Data: %s 0x%x\n", len,
                proto, nb_sections, mode, globtype, data16);
        break;
      case 4:
        dev_dbg(repeat, "%sMAINTAG:(%d) %c SIZE: %d Data: %s 0x%x\n", len,
                proto, nb_sections, mode, globtype, data32);
        break;
      }
      break;
    case TYPE_GLOBAL:
      switch (proto) {
      case TAG_GLOB_USAGE: /*
                            * First time we hit the global usage tag,
                            * it should tell us the type of device
                            */
        if (device->in == 0)
          device->in = data;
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
        total_len = 0;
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
      if (proto < TAG_GLOB_MAX) {
        switch (mode) {
        case 1:
          dev_dbg(repeat, "%sGLOBALTAG:%s(%d) SIZE: %d Data: 0x%x\n", len,
                  globtype, proto, mode, data);
          header[proto] = data;
          break;
        case 2:
          dev_dbg(repeat, "%sGLOBALTAG:%s(%d) SIZE: %d Data: 0x%x\n", len,
                  globtype, proto, mode, data16);
          header[proto] = data16;
          break;
        case 4:
          dev_dbg(repeat, "%sGLOBALTAG:%s(%d) SIZE: %d Data: 0x%x\n", len,
                  globtype, proto, mode, data32);
          header[proto] = data32;
          break;
        }
      } else {
        dev_dbg(repeat, "%sGLOBALTAG: ILLEGAL TAG:%d SIZE: %d\n", len, proto,
                mode);
      }
      break;
    case TYPE_LOCAL:
      switch (proto) {
      case TAG_GLOB_USAGE:
        strcpy(globtype, "USAGE"); /* Always 1 byte */
        in = data;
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
      switch (mode) {
      case 1:
        dev_dbg(repeat, "%sLOCALTAG:(%d) %s SIZE: %d Data: 0x%x\n", len, proto,
                globtype, mode, data);
        break;
      case 2:
        dev_dbg(repeat, "%sLOCALTAG:(%d) %s SIZE: %d Data: 0x%x\n", len, proto,
                globtype, mode, data16);
        break;
      case 4:
        dev_dbg(repeat, "%sLOCALTAG:(%d) %s SIZE: %d Data: 0x%x\n", len, proto,
                globtype, mode, data32);
        break;
      }
      break;
    }
  }
}