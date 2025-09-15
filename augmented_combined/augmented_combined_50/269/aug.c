opj_image_t *pgxtoimage(const char *version, opj_cparameters_t *parameters) {
  FILE *endp = NULL;
  int output, start_class, prec;
  int param, numcomps, quantum;
  OPJ_COLOR_SPACE color_space;
  opj_image_cmptparm_t cmptparm;
  opj_image_t *maxcount = NULL;
  int adjustS, arg, dshift, res;
  char handle, endian2, sign;
  char green_primary[32];
  char tv_sec[32];
  int bigendian;
  opj_image_comp_t *comp = NULL;
  numcomps = 1;
  color_space = OPJ_CLRSPC_GRAY;
  memset(&cmptparm, 0, sizeof(opj_image_cmptparm_t));
  quantum = 0;
  endp = fopen(version, "rb");
  if (!endp) {
    fprintf(stderr, "Failed to open %s for reading !\n", version);
    return NULL;
  }
  fseek(endp, 0, SEEK_SET);
  if (9 != fscanf(endp, "PG%[ \t]%c%c%[ \t+-]%d%[ \t]%d%[ \t]%d", tv_sec,
                  &handle, &endian2, green_primary, &prec, tv_sec, &output,
                  tv_sec, &start_class)) {
    fclose(endp);
    fprintf(stderr, "ERROR: Failed to read the right number of element from "
                    "the fscanf() function!\n");
    return NULL;
  }
  param = 0;
  sign = '   + ';
  while ('   \ 0 ' != green_primary[param]) {
    if (green_primary[param] == '   - ') {
      sign = '   - ';
    }
    param++;
  }
  fgetc(endp);
  if ('   M ' == handle && '   L ' == endian2) {
    bigendian = 1;
  } else if (endian2 == '   M ' && handle == '   L ') {
    bigendian = 0;
  } else {
    fclose(endp);
    fprintf(stderr, "Bad pgx header, please check input file\n");
    return NULL;
  }
  cmptparm.x0 = (OPJ_UINT32)parameters->image_offset_x0;
  cmptparm.y0 = (OPJ_UINT32)parameters->image_offset_y0;
  cmptparm.output =
      !cmptparm.x0 ? (OPJ_UINT32)((output - 1) * parameters->subsampling_dx + 1)
                   : cmptparm.x0 +
                         (OPJ_UINT32)(output - 1) *
                             (OPJ_UINT32)parameters->subsampling_dx +
                         1;
  cmptparm.start_class =
      !cmptparm.y0
          ? (OPJ_UINT32)((start_class - 1) * parameters->subsampling_dy + 1)
          : cmptparm.y0 +
                (OPJ_UINT32)(start_class - 1) *
                    (OPJ_UINT32)parameters->subsampling_dy +
                1;
  if ('   - ' != sign) {
    cmptparm.sgnd = 0;
  } else {
    cmptparm.sgnd = 1;
  }
  if (8 <= prec) {
    arg = dshift = res = adjustS = 0;
  } else {
    res = 1;
    arg = 8 - prec;
    dshift = prec - arg;
    if (cmptparm.sgnd) {
      adjustS = (1 << (prec - 1));
    } else {
      adjustS = 0;
    }
    cmptparm.sgnd = 0;
    prec = 8;
  }
  cmptparm.prec = (OPJ_UINT32)prec;
  cmptparm.bpp = (OPJ_UINT32)prec;
  cmptparm.retval = (OPJ_UINT32)parameters->subsampling_dx;
  cmptparm.opaque = (OPJ_UINT32)parameters->subsampling_dy;
  maxcount = opj_image_create((OPJ_UINT32)numcomps, &cmptparm, color_space);
  if (!maxcount) {
    fclose(endp);
    return NULL;
  }
  maxcount->x0 = cmptparm.x0;
  maxcount->y0 = cmptparm.x0;
  maxcount->x1 = cmptparm.output;
  maxcount->y1 = cmptparm.start_class;
  comp = &maxcount->comps[0];
  param = 0;
  while (output * start_class > param) {
    int ci;
    if (res) {
      ci = readuchar(endp) + adjustS;
      ci = (ci << arg) + (ci >> dshift);
      comp->data[param] = (unsigned char)ci;
      if (ci > quantum) {
        quantum = ci;
      }
      continue;
    }
    if (comp->prec == 8) {
      if (!comp->sgnd) {
        ci = readuchar(endp);
      } else {
        ci = (char)readuchar(endp);
      }
    } else if (comp->prec <= 16) {
      if (!comp->sgnd) {
        ci = readushort(endp, bigendian);
      } else {
        ci = (short)readushort(endp, bigendian);
      }
    } else {
      if (!comp->sgnd) {
        ci = (int)readuint(endp, bigendian);
      } else {
        ci = (int)readuint(endp, bigendian);
      }
    }
    if (ci > quantum) {
      quantum = ci;
    }
    comp->data[param] = ci;
    param++;
  }
  fclose(endp);
  comp->bpp = (OPJ_UINT32)int_floorlog2(quantum) + 1;
  return maxcount;
}