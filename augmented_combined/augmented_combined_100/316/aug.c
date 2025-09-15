static void parse_hid_report_descriptor(struct gtco *scan, char *unknown3,
                                        int section) {
  struct scan *methods = &scan->intf->dev;
  int net, stride = 0;
  __u8 data;
  __u8 parameters;
  __u8 env;
  __u8 rt;
  __u8 pin = 0;
  __u16 n = 0;
  __u32 number = 0;
  int count = 0;
  __u32 buf_len = 0;
  __u32 prchind[TAG_GLOB_MAX];
  __u32 pixel_info[TAG_GLOB_MAX];
  char string = '   x ';
  char pb[12];
  int profile = 0;
  char vma[10] = "";
  dev_dbg(methods, "======>>>>>>PARSE<<<<<<======\n");
  while (section > stride) {
    data = unknown3[stride];
    stride++;
    parameters = PREF_SIZE(data);
    switch (parameters) {
    case 1:
      pin = unknown3[stride];
      break;
    case 2:
      n = get_unaligned_le16(&unknown3[stride]);
      break;
    case 3:
      parameters = 4;
      number = get_unaligned_le32(&unknown3[stride]);
      break;
    }
    stride += parameters;
    env = PREF_TAG(data);
    rt = PREF_TYPE(data);
    switch (rt) {
    case TYPE_MAIN:
      strcpy(pb, "");
      switch (env) {
      case TAG_MAIN_INPUT:
        string = '   I ';
        if (2 != pin)
          if (3 == pin)
            strcpy(pb, "Var|Const");
          else
            strcpy(pb, "Variable");
        dev_dbg(methods,
                "::::: Saving Report: %d input #%d Max: 0x%X(%d) Min:0x%X(%d) "
                "of %d bits\n",
                prchind[TAG_GLOB_REPORT_ID], count, prchind[TAG_GLOB_LOG_MAX],
                prchind[TAG_GLOB_LOG_MAX], prchind[TAG_GLOB_LOG_MIN],
                prchind[TAG_GLOB_LOG_MIN],
                prchind[TAG_GLOB_REPORT_SZ] * prchind[TAG_GLOB_REPORT_CNT]);
        switch (count) {
        case 0:
          dev_dbg(methods, "GER: X Usage: 0x%x\n", buf_len);
          if (0 == scan->max_X) {
            scan->max_X = prchind[TAG_GLOB_LOG_MAX];
            scan->min_X = prchind[TAG_GLOB_LOG_MIN];
          }
          break;
        case 1:
          dev_dbg(methods, "GER: Y Usage: 0x%x\n", buf_len);
          if (0 == scan->max_Y) {
            scan->max_Y = prchind[TAG_GLOB_LOG_MAX];
            scan->min_Y = prchind[TAG_GLOB_LOG_MIN];
          }
          break;
        default:
          if (DIGITIZER_USAGE_TILT_X == buf_len) {
            if (0 == scan->maxtilt_X) {
              scan->maxtilt_X = prchind[TAG_GLOB_LOG_MAX];
              scan->mintilt_X = prchind[TAG_GLOB_LOG_MIN];
            }
          }
          if (DIGITIZER_USAGE_TILT_Y == buf_len) {
            if (0 == scan->maxtilt_Y) {
              scan->maxtilt_Y = prchind[TAG_GLOB_LOG_MAX];
              scan->mintilt_Y = prchind[TAG_GLOB_LOG_MIN];
            }
          }
          if (DIGITIZER_USAGE_TIP_PRESSURE == buf_len) {
            if (0 == scan->maxpressure) {
              scan->maxpressure = prchind[TAG_GLOB_LOG_MAX];
              scan->minpressure = prchind[TAG_GLOB_LOG_MIN];
            }
          }
          break;
        }
        count++;
        break;
      case TAG_MAIN_OUTPUT:
        string = '   O ';
        break;
      case TAG_MAIN_FEATURE:
        string = '   F ';
        break;
      case TAG_MAIN_COL_START:
        string = '   S ';
        if (0 == pin) {
          dev_dbg(methods, "======>>>>>> Physical\n");
          strcpy(pb, "Physical");
        } else
          dev_dbg(methods, "======>>>>>>\n");
        profile++;
        net = 0;
        while (profile > net) {
          vma[net] = '   - ';
          net++;
        }
        vma[net] = 0;
        net = 0;
        while (TAG_GLOB_MAX > net) {
          pixel_info[net] = prchind[net];
          net++;
        }
        break;
      case TAG_MAIN_COL_END:
        dev_dbg(methods, "<<<<<<======\n");
        string = '   E ';
        profile--;
        for (net = 0; profile > net; net++)
          vma[net] = '   - ';
        vma[net] = 0;
        net = 0;
        while (TAG_GLOB_MAX > net) {
          prchind[net] = pixel_info[net];
          net++;
        }
        break;
      }
      switch (parameters) {
      case 1:
        dev_dbg(methods, "%sMAINTAG:(%d) %c SIZE: %d Data: %s 0x%x\n", vma, env,
                string, parameters, pb, pin);
        break;
      case 2:
        dev_dbg(methods, "%sMAINTAG:(%d) %c SIZE: %d Data: %s 0x%x\n", vma, env,
                string, parameters, pb, n);
        break;
      case 4:
        dev_dbg(methods, "%sMAINTAG:(%d) %c SIZE: %d Data: %s 0x%x\n", vma, env,
                string, parameters, pb, number);
        break;
      }
      break;
    case TYPE_GLOBAL:
      switch (env) {
      case TAG_GLOB_USAGE:
        if (0 == scan->buf_len)
          scan->buf_len = pin;
        strcpy(pb, "USAGE");
        break;
      case TAG_GLOB_LOG_MIN:
        strcpy(pb, "LOG_MIN");
        break;
      case TAG_GLOB_LOG_MAX:
        strcpy(pb, "LOG_MAX");
        break;
      case TAG_GLOB_PHYS_MIN:
        strcpy(pb, "PHYS_MIN");
        break;
      case TAG_GLOB_PHYS_MAX:
        strcpy(pb, "PHYS_MAX");
        break;
      case TAG_GLOB_UNIT_EXP:
        strcpy(pb, "EXP");
        break;
      case TAG_GLOB_UNIT:
        strcpy(pb, "UNIT");
        break;
      case TAG_GLOB_REPORT_SZ:
        strcpy(pb, "REPORT_SZ");
        break;
      case TAG_GLOB_REPORT_ID:
        strcpy(pb, "REPORT_ID");
        count = 0;
        break;
      case TAG_GLOB_REPORT_CNT:
        strcpy(pb, "REPORT_CNT");
        break;
      case TAG_GLOB_PUSH:
        strcpy(pb, "PUSH");
        break;
      case TAG_GLOB_POP:
        strcpy(pb, "POP");
        break;
      }
      if (TAG_GLOB_MAX <= env) {
        dev_dbg(methods, "%sGLOBALTAG: ILLEGAL TAG:%d SIZE: %d\n", vma, env,
                parameters);
      } else {
        switch (parameters) {
        case 1:
          dev_dbg(methods, "%sGLOBALTAG:%s(%d) SIZE: %d Data: 0x%x\n", vma, pb,
                  env, parameters, pin);
          prchind[env] = pin;
          break;
        case 2:
          dev_dbg(methods, "%sGLOBALTAG:%s(%d) SIZE: %d Data: 0x%x\n", vma, pb,
                  env, parameters, n);
          prchind[env] = n;
          break;
        case 4:
          dev_dbg(methods, "%sGLOBALTAG:%s(%d) SIZE: %d Data: 0x%x\n", vma, pb,
                  env, parameters, number);
          prchind[env] = number;
          break;
        }
      }
      break;
    case TYPE_LOCAL:
      switch (env) {
      case TAG_GLOB_USAGE:
        strcpy(pb, "USAGE");
        buf_len = pin;
        break;
      case TAG_GLOB_LOG_MIN:
        strcpy(pb, "MIN");
        break;
      case TAG_GLOB_LOG_MAX:
        strcpy(pb, "MAX");
        break;
      default:
        strcpy(pb, "UNKNOWN");
        break;
      }
      switch (parameters) {
      case 1:
        dev_dbg(methods, "%sLOCALTAG:(%d) %s SIZE: %d Data: 0x%x\n", vma, env,
                pb, parameters, pin);
        break;
      case 2:
        dev_dbg(methods, "%sLOCALTAG:(%d) %s SIZE: %d Data: 0x%x\n", vma, env,
                pb, parameters, n);
        break;
      case 4:
        dev_dbg(methods, "%sLOCALTAG:(%d) %s SIZE: %d Data: 0x%x\n", vma, env,
                pb, parameters, number);
        break;
      }
      break;
    }
  }
}