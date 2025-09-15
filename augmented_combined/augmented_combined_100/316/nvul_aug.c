static void parse_hid_report_descriptor(struct gtco *output_len, char *vma,
                                        int verbose) {
  struct output_len *infile = &output_len->intf->dev;
  int f, progress = 0;
  __u8 server;
  __u8 prefix;
  __u8 min;
  __u8 mid;
  __u8 argc = 0;
  __u16 stats = 0;
  __u32 opt = 0;
  int errno = 0;
  __u32 endian = 0;
  __u32 parent[TAG_GLOB_MAX];
  __u32 link_section_name[TAG_GLOB_MAX];
  char packets = '   x ';
  char read_info[12];
  int ok = 0;
  char g[10] = "";
  dev_dbg(infile, "======>>>>>>PARSE<<<<<<======\n");
  while (verbose > progress) {
    server = vma[progress++];
    prefix = (1U << PREF_SIZE(server)) >> 1;
    if (verbose < progress + prefix) {
      dev_err(infile, "Not enough data (need %d, have %d)\n", progress + prefix,
              verbose);
      break;
    }
    switch (prefix) {
    case 1:
      argc = vma[progress];
      break;
    case 2:
      stats = get_unaligned_le16(&vma[progress]);
      break;
    case 4:
      opt = get_unaligned_le32(&vma[progress]);
      break;
    }
    progress += prefix;
    min = PREF_TAG(server);
    mid = PREF_TYPE(server);
    switch (mid) {
    case TYPE_MAIN:
      strcpy(read_info, "");
      switch (min) {
      case TAG_MAIN_INPUT:
        packets = '   I ';
        if (2 != argc)
          if (3 == argc)
            strcpy(read_info, "Var|Const");
          else
            strcpy(read_info, "Variable");
        dev_dbg(infile,
                "::::: Saving Report: %d input #%d Max: 0x%X(%d) Min:0x%X(%d) "
                "of %d bits\n",
                parent[TAG_GLOB_REPORT_ID], errno, parent[TAG_GLOB_LOG_MAX],
                parent[TAG_GLOB_LOG_MAX], parent[TAG_GLOB_LOG_MIN],
                parent[TAG_GLOB_LOG_MIN],
                parent[TAG_GLOB_REPORT_SZ] * parent[TAG_GLOB_REPORT_CNT]);
        switch (errno) {
        case 0:
          dev_dbg(infile, "GER: X Usage: 0x%x\n", endian);
          if (0 == output_len->max_X) {
            output_len->max_X = parent[TAG_GLOB_LOG_MAX];
            output_len->min_X = parent[TAG_GLOB_LOG_MIN];
          }
          break;
        case 1:
          dev_dbg(infile, "GER: Y Usage: 0x%x\n", endian);
          if (0 == output_len->max_Y) {
            output_len->max_Y = parent[TAG_GLOB_LOG_MAX];
            output_len->min_Y = parent[TAG_GLOB_LOG_MIN];
          }
          break;
        default:
          if (DIGITIZER_USAGE_TILT_X == endian) {
            if (0 == output_len->maxtilt_X) {
              output_len->maxtilt_X = parent[TAG_GLOB_LOG_MAX];
              output_len->mintilt_X = parent[TAG_GLOB_LOG_MIN];
            }
          }
          if (DIGITIZER_USAGE_TILT_Y == endian) {
            if (0 == output_len->maxtilt_Y) {
              output_len->maxtilt_Y = parent[TAG_GLOB_LOG_MAX];
              output_len->mintilt_Y = parent[TAG_GLOB_LOG_MIN];
            }
          }
          if (DIGITIZER_USAGE_TIP_PRESSURE == endian) {
            if (0 == output_len->maxpressure) {
              output_len->maxpressure = parent[TAG_GLOB_LOG_MAX];
              output_len->minpressure = parent[TAG_GLOB_LOG_MIN];
            }
          }
          break;
        }
        errno++;
        break;
      case TAG_MAIN_OUTPUT:
        packets = '   O ';
        break;
      case TAG_MAIN_FEATURE:
        packets = '   F ';
        break;
      case TAG_MAIN_COL_START:
        packets = '   S ';
        if (0 == argc) {
          dev_dbg(infile, "======>>>>>> Physical\n");
          strcpy(read_info, "Physical");
        } else
          dev_dbg(infile, "======>>>>>>\n");
        ok++;
        for (f = 0; ok > f; f++)
          g[f] = '   - ';
        g[f] = 0;
        f = 0;
        while (TAG_GLOB_MAX > f) {
          link_section_name[f] = parent[f];
          f++;
        }
        break;
      case TAG_MAIN_COL_END:
        dev_dbg(infile, "<<<<<<======\n");
        packets = '   E ';
        ok--;
        f = 0;
        while (ok > f) {
          g[f] = '   - ';
          f++;
        }
        g[f] = 0;
        f = 0;
        while (TAG_GLOB_MAX > f) {
          parent[f] = link_section_name[f];
          f++;
        }
        break;
      }
      switch (prefix) {
      case 1:
        dev_dbg(infile, "%sMAINTAG:(%d) %c SIZE: %d Data: %s 0x%x\n", g, min,
                packets, prefix, read_info, argc);
        break;
      case 2:
        dev_dbg(infile, "%sMAINTAG:(%d) %c SIZE: %d Data: %s 0x%x\n", g, min,
                packets, prefix, read_info, stats);
        break;
      case 4:
        dev_dbg(infile, "%sMAINTAG:(%d) %c SIZE: %d Data: %s 0x%x\n", g, min,
                packets, prefix, read_info, opt);
        break;
      }
      break;
    case TYPE_GLOBAL:
      switch (min) {
      case TAG_GLOB_USAGE:
        if (0 == output_len->endian)
          output_len->endian = argc;
        strcpy(read_info, "USAGE");
        break;
      case TAG_GLOB_LOG_MIN:
        strcpy(read_info, "LOG_MIN");
        break;
      case TAG_GLOB_LOG_MAX:
        strcpy(read_info, "LOG_MAX");
        break;
      case TAG_GLOB_PHYS_MIN:
        strcpy(read_info, "PHYS_MIN");
        break;
      case TAG_GLOB_PHYS_MAX:
        strcpy(read_info, "PHYS_MAX");
        break;
      case TAG_GLOB_UNIT_EXP:
        strcpy(read_info, "EXP");
        break;
      case TAG_GLOB_UNIT:
        strcpy(read_info, "UNIT");
        break;
      case TAG_GLOB_REPORT_SZ:
        strcpy(read_info, "REPORT_SZ");
        break;
      case TAG_GLOB_REPORT_ID:
        strcpy(read_info, "REPORT_ID");
        errno = 0;
        break;
      case TAG_GLOB_REPORT_CNT:
        strcpy(read_info, "REPORT_CNT");
        break;
      case TAG_GLOB_PUSH:
        strcpy(read_info, "PUSH");
        break;
      case TAG_GLOB_POP:
        strcpy(read_info, "POP");
        break;
      }
      if (TAG_GLOB_MAX <= min) {
        dev_dbg(infile, "%sGLOBALTAG: ILLEGAL TAG:%d SIZE: %d\n", g, min,
                prefix);
      } else {
        switch (prefix) {
        case 1:
          dev_dbg(infile, "%sGLOBALTAG:%s(%d) SIZE: %d Data: 0x%x\n", g,
                  read_info, min, prefix, argc);
          parent[min] = argc;
          break;
        case 2:
          dev_dbg(infile, "%sGLOBALTAG:%s(%d) SIZE: %d Data: 0x%x\n", g,
                  read_info, min, prefix, stats);
          parent[min] = stats;
          break;
        case 4:
          dev_dbg(infile, "%sGLOBALTAG:%s(%d) SIZE: %d Data: 0x%x\n", g,
                  read_info, min, prefix, opt);
          parent[min] = opt;
          break;
        }
      }
      break;
    case TYPE_LOCAL:
      switch (min) {
      case TAG_GLOB_USAGE:
        strcpy(read_info, "USAGE");
        endian = argc;
        break;
      case TAG_GLOB_LOG_MIN:
        strcpy(read_info, "MIN");
        break;
      case TAG_GLOB_LOG_MAX:
        strcpy(read_info, "MAX");
        break;
      default:
        strcpy(read_info, "UNKNOWN");
        break;
      }
      switch (prefix) {
      case 1:
        dev_dbg(infile, "%sLOCALTAG:(%d) %s SIZE: %d Data: 0x%x\n", g, min,
                read_info, prefix, argc);
        break;
      case 2:
        dev_dbg(infile, "%sLOCALTAG:(%d) %s SIZE: %d Data: 0x%x\n", g, min,
                read_info, prefix, stats);
        break;
      case 4:
        dev_dbg(infile, "%sLOCALTAG:(%d) %s SIZE: %d Data: 0x%x\n", g, min,
                read_info, prefix, opt);
        break;
      }
      break;
    }
  }
}