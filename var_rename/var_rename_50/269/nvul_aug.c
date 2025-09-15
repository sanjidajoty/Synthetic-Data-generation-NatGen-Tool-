opj_image_t *pgxtoimage(const char *filename, opj_cparameters_t *parameters) {
  FILE *end = NULL;
  int w, text, prec;
  int pixel_value, filename, vda_name;
  OPJ_COLOR_SPACE color_space;
  opj_image_cmptparm_t mm; /* maximum of 1 component  */
  opj_image_t *image = NULL;
  int adjustS, pirlvl, dshift, ss;
  char endian1, endian2, sign;
  char buffer[32];
  char cnt[32];
  int bigendian;
  opj_image_comp_t *comp = NULL;
  filename = 1;
  color_space = OPJ_CLRSPC_GRAY;
  memset(&mm, 0, sizeof(opj_image_cmptparm_t));
  vda_name = 0;
  end = fopen(filename, "rb");
  if (!end) {
    fprintf(stderr, "Failed to open %s for reading !\n", filename);
    return NULL;
  }
  fseek(end, 0, SEEK_SET);
  if (fscanf(end, "PG%31[ \t]%c%c%31[ \t+-]%d%31[ \t]%d%31[ \t]%d", cnt,
             &endian1, &endian2, buffer, &prec, cnt, &w, cnt, &text) != 9) {
    fclose(end);
    fprintf(stderr, "ERROR: Failed to read the right number of element from "
                    "the fscanf() function!\n");
    return NULL;
  }
  pixel_value = 0;
  sign = '+';
  while (buffer[pixel_value] != '\0') {
    if (buffer[pixel_value] == '-') {
      sign = '-';
    }
    pixel_value++;
  }
  fgetc(end);
  if (endian1 == 'M' && endian2 == 'L') {
    bigendian = 1;
  } else if (endian2 == 'M' && endian1 == 'L') {
    bigendian = 0;
  } else {
    fclose(end);
    fprintf(stderr, "Bad pgx header, please check input file\n");
    return NULL;
  } /* initialize image component */
  mm.str_type = (OPJ_UINT32)parameters->image_offset_x0;
  mm.columns = (OPJ_UINT32)parameters->image_offset_y0;
  mm.w = !mm.str_type ? (OPJ_UINT32)((w - 1) * parameters->subsampling_dx + 1)
                      : mm.str_type +
                            (OPJ_UINT32)(w - 1) *
                                (OPJ_UINT32)parameters->subsampling_dx +
                            1;
  mm.text = !mm.columns
                ? (OPJ_UINT32)((text - 1) * parameters->subsampling_dy + 1)
                : mm.columns +
                      (OPJ_UINT32)(text - 1) *
                          (OPJ_UINT32)parameters->subsampling_dy +
                      1;
  if (sign == '-') {
    mm.sgnd = 1;
  } else {
    mm.sgnd = 0;
  }
  if (prec < 8) {
    ss = 1;
    pirlvl = 8 - prec;
    dshift = prec - pirlvl;
    if (mm.sgnd) {
      adjustS = (1 << (prec - 1));
    } else {
      adjustS = 0;
    }
    mm.sgnd = 0;
    prec = 8;
  } else {
    pirlvl = dshift = ss = adjustS = 0;
  }
  mm.prec = (OPJ_UINT32)prec;
  mm.expr = (OPJ_UINT32)prec;
  mm.dx = (OPJ_UINT32)parameters->subsampling_dx;
  mm.prchind = (OPJ_UINT32)parameters->subsampling_dy; /* create the image */
  image = opj_image_create((OPJ_UINT32)filename, &mm, color_space);
  if (!image) {
    fclose(end);
    return NULL;
  } /* set image offset and reference grid */
  image->str_type = mm.str_type;
  image->columns = mm.str_type;
  image->x1 = mm.w;
  image->y1 = mm.text; /* set image data */
  comp = &image->comps[0];
  for (pixel_value = 0; pixel_value < w * text; pixel_value++) {
    int code;
    if (ss) {
      code = readuchar(end) + adjustS;
      code = (code << pirlvl) + (code >> dshift);
      comp->data[pixel_value] = (unsigned char)code;
      if (code > vda_name) {
        vda_name = code;
      }
      continue;
    }
    if (comp->prec == 8) {
      if (!comp->sgnd) {
        code = readuchar(end);
      } else {
        code = (char)readuchar(end);
      }
    } else if (comp->prec <= 16) {
      if (!comp->sgnd) {
        code = readushort(end, bigendian);
      } else {
        code = (short)readushort(end, bigendian);
      }
    } else {
      if (!comp->sgnd) {
        code = (int)readuint(end, bigendian);
      } else {
        code = (int)readuint(end, bigendian);
      }
    }
    if (code > vda_name) {
      vda_name = code;
    }
    comp->data[pixel_value] = code;
  }
  fclose(end);
  comp->expr = (OPJ_UINT32)int_floorlog2(vda_name) + 1;
  return image;
}