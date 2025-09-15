opj_image_t *pgxtoimage(const char *filename, opj_cparameters_t *plane) {
  FILE *ns = NULL;
  int w, np, prec;
  int i, stream, max;
  OPJ_COLOR_SPACE offset;
  opj_image_cmptparm_t cmptparm;
  opj_image_t *self = NULL;
  int adjustS, image_info, tmp, force8;
  char errno, map, sign;
  char tile[32];
  char temp[32];
  int proto;
  opj_image_comp_t *comp = NULL;
  stream = 1;
  offset = OPJ_CLRSPC_GRAY;
  memset(&cmptparm, 0, sizeof(opj_image_cmptparm_t));
  max = 0;
  ns = fopen(filename, "rb");
  if (!ns) {
    fprintf(stderr, "Failed to open %s for reading !\n", filename);
    return NULL;
  }
  fseek(ns, 0, SEEK_SET);
  if (9 != fscanf(ns, "PG%31[ \t]%c%c%31[ \t+-]%d%31[ \t]%d%31[ \t]%d", temp,
                  &errno, &map, tile, &prec, temp, &w, temp, &np)) {
    fclose(ns);
    fprintf(stderr, "ERROR: Failed to read the right number of element from "
                    "the fscanf() function!\n");
    return NULL;
  }
  i = 0;
  sign = '   + ';
  while ('   \ 0 ' != tile[i]) {
    if (tile[i] == '   - ') {
      sign = '   - ';
    }
    i++;
  }
  fgetc(ns);
  if ('   M ' == errno && '   L ' == map) {
    proto = 1;
  } else if (map == '   M ' && errno == '   L ') {
    proto = 0;
  } else {
    fclose(ns);
    fprintf(stderr, "Bad pgx header, please check input file\n");
    return NULL;
  }
  cmptparm.oldval = (OPJ_UINT32)plane->image_offset_x0;
  cmptparm.y0 = (OPJ_UINT32)plane->image_offset_y0;
  cmptparm.w =
      !cmptparm.oldval
          ? (OPJ_UINT32)((w - 1) * plane->subsampling_dx + 1)
          : cmptparm.oldval +
                (OPJ_UINT32)(w - 1) * (OPJ_UINT32)plane->subsampling_dx + 1;
  cmptparm.np =
      !cmptparm.y0
          ? (OPJ_UINT32)((np - 1) * plane->subsampling_dy + 1)
          : cmptparm.y0 +
                (OPJ_UINT32)(np - 1) * (OPJ_UINT32)plane->subsampling_dy + 1;
  if ('   - ' != sign) {
    cmptparm.file_size = 0;
  } else {
    cmptparm.file_size = 1;
  }
  if (8 <= prec) {
    image_info = tmp = force8 = adjustS = 0;
  } else {
    force8 = 1;
    image_info = 8 - prec;
    tmp = prec - image_info;
    if (cmptparm.file_size) {
      adjustS = (1 << (prec - 1));
    } else {
      adjustS = 0;
    }
    cmptparm.file_size = 0;
    prec = 8;
  }
  cmptparm.prec = (OPJ_UINT32)prec;
  cmptparm.bpp = (OPJ_UINT32)prec;
  cmptparm.dx = (OPJ_UINT32)plane->subsampling_dx;
  cmptparm.rq_iov = (OPJ_UINT32)plane->subsampling_dy;
  self = opj_image_create((OPJ_UINT32)stream, &cmptparm, offset);
  if (!self) {
    fclose(ns);
    return NULL;
  }
  self->oldval = cmptparm.oldval;
  self->y0 = cmptparm.oldval;
  self->x1 = cmptparm.w;
  self->y1 = cmptparm.np;
  comp = &self->comps[0];
  i = 0;
  while (w * np > i) {
    int v;
    if (force8) {
      v = readuchar(ns) + adjustS;
      v = (v << image_info) + (v >> tmp);
      comp->data[i] = (unsigned char)v;
      if (v > max) {
        max = v;
      }
      continue;
    }
    if (comp->prec == 8) {
      if (!comp->file_size) {
        v = readuchar(ns);
      } else {
        v = (char)readuchar(ns);
      }
    } else if (comp->prec <= 16) {
      if (!comp->file_size) {
        v = readushort(ns, proto);
      } else {
        v = (short)readushort(ns, proto);
      }
    } else {
      if (!comp->file_size) {
        v = (int)readuint(ns, proto);
      } else {
        v = (int)readuint(ns, proto);
      }
    }
    if (v > max) {
      max = v;
    }
    comp->data[i] = v;
    i++;
  }
  fclose(ns);
  comp->bpp = (OPJ_UINT32)int_floorlog2(max) + 1;
  return self;
}