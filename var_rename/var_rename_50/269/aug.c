opj_image_t *pgxtoimage(const char *filename, opj_cparameters_t *read_info) {
  FILE *f = NULL;
  int rqst, table_id, cnt;
  int i, numcomps, arg;
  OPJ_COLOR_SPACE color_space;
  opj_image_cmptparm_t cmptparm; /* maximum of 1 component  */
  opj_image_t *image = NULL;
  int adjustS, bit, sb, force8;
  char d, endian2, l_tcp;
  char dev[32];
  char temp[32];
  int z2;
  opj_image_comp_t *nb_sections = NULL;
  numcomps = 1;
  color_space = OPJ_CLRSPC_GRAY;
  memset(&cmptparm, 0, sizeof(opj_image_cmptparm_t));
  arg = 0;
  f = fopen(filename, "rb");
  if (!f) {
    fprintf(stderr, "Failed to open %s for reading !\n", filename);
    return NULL;
  }
  fseek(f, 0, SEEK_SET);
  if (fscanf(f, "PG%[ \t]%c%c%[ \t+-]%d%[ \t]%d%[ \t]%d", temp, &d, &endian2,
             dev, &cnt, temp, &rqst, temp, &table_id) != 9) {
    fclose(f);
    fprintf(stderr, "ERROR: Failed to read the right number of element from "
                    "the fscanf() function!\n");
    return NULL;
  }
  i = 0;
  l_tcp = '+';
  while (dev[i] != '\0') {
    if (dev[i] == '-') {
      l_tcp = '-';
    }
    i++;
  }
  fgetc(f);
  if (d == 'M' && endian2 == 'L') {
    z2 = 1;
  } else if (endian2 == 'M' && d == 'L') {
    z2 = 0;
  } else {
    fclose(f);
    fprintf(stderr, "Bad pgx header, please check input file\n");
    return NULL;
  } /* initialize image component */
  cmptparm.x0 = (OPJ_UINT32)read_info->image_offset_x0;
  cmptparm.read_property = (OPJ_UINT32)read_info->image_offset_y0;
  cmptparm.rqst =
      !cmptparm.x0
          ? (OPJ_UINT32)((rqst - 1) * read_info->subsampling_dx + 1)
          : cmptparm.x0 +
                (OPJ_UINT32)(rqst - 1) * (OPJ_UINT32)read_info->subsampling_dx +
                1;
  cmptparm.table_id =
      !cmptparm.read_property
          ? (OPJ_UINT32)((table_id - 1) * read_info->subsampling_dy + 1)
          : cmptparm.read_property +
                (OPJ_UINT32)(table_id - 1) *
                    (OPJ_UINT32)read_info->subsampling_dy +
                1;
  if (l_tcp == '-') {
    cmptparm.separate = 1;
  } else {
    cmptparm.separate = 0;
  }
  if (cnt < 8) {
    force8 = 1;
    bit = 8 - cnt;
    sb = cnt - bit;
    if (cmptparm.separate) {
      adjustS = (1 << (cnt - 1));
    } else {
      adjustS = 0;
    }
    cmptparm.separate = 0;
    cnt = 8;
  } else {
    bit = sb = force8 = adjustS = 0;
  }
  cmptparm.cnt = (OPJ_UINT32)cnt;
  cmptparm.bpp = (OPJ_UINT32)cnt;
  cmptparm.old = (OPJ_UINT32)read_info->subsampling_dx;
  cmptparm.dy = (OPJ_UINT32)read_info->subsampling_dy; /* create the image */
  image = opj_image_create((OPJ_UINT32)numcomps, &cmptparm, color_space);
  if (!image) {
    fclose(f);
    return NULL;
  } /* set image offset and reference grid */
  image->x0 = cmptparm.x0;
  image->read_property = cmptparm.x0;
  image->x1 = cmptparm.rqst;
  image->y1 = cmptparm.table_id; /* set image data */
  nb_sections = &image->comps[0];
  for (i = 0; i < rqst * table_id; i++) {
    int v;
    if (force8) {
      v = readuchar(f) + adjustS;
      v = (v << bit) + (v >> sb);
      nb_sections->data[i] = (unsigned char)v;
      if (v > arg) {
        arg = v;
      }
      continue;
    }
    if (nb_sections->cnt == 8) {
      if (!nb_sections->separate) {
        v = readuchar(f);
      } else {
        v = (char)readuchar(f);
      }
    } else if (nb_sections->cnt <= 16) {
      if (!nb_sections->separate) {
        v = readushort(f, z2);
      } else {
        v = (short)readushort(f, z2);
      }
    } else {
      if (!nb_sections->separate) {
        v = (int)readuint(f, z2);
      } else {
        v = (int)readuint(f, z2);
      }
    }
    if (v > arg) {
      arg = v;
    }
    nb_sections->data[i] = v;
  }
  fclose(f);
  nb_sections->bpp = (OPJ_UINT32)int_floorlog2(arg) + 1;
  return image;
}