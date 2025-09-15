opj_image_t *pgxtoimage(const char *output, opj_cparameters_t *pin) {
  FILE *compact_pixels = NULL;
  int v, stream, str;
  int magic, test, property;
  OPJ_COLOR_SPACE z;
  opj_image_cmptparm_t key; /* maximum of 1 component  */
  opj_image_t *zalloc = NULL;
  int adjustS, tile_width, info, substrs;
  char rpy, ns, green;
  char opcode[32];
  char st[32];
  int minlen;
  opj_image_comp_t *mm = NULL;
  test = 1;
  z = OPJ_CLRSPC_GRAY;
  memset(&key, 0, sizeof(opj_image_cmptparm_t));
  property = 0;
  compact_pixels = fopen(output, "rb");
  if (!compact_pixels) {
    fprintf(stderr, "Failed to open %s for reading !\n", output);
    return NULL;
  }
  fseek(compact_pixels, 0, SEEK_SET);
  if (fscanf(compact_pixels, "PG%[ \t]%c%c%[ \t+-]%d%[ \t]%d%[ \t]%d", st, &rpy,
             &ns, opcode, &str, st, &v, st, &stream) != 9) {
    fclose(compact_pixels);
    fprintf(stderr, "ERROR: Failed to read the right number of element from "
                    "the fscanf() function!\n");
    return NULL;
  }
  magic = 0;
  green = '+';
  while (opcode[magic] != '\0') {
    if (opcode[magic] == '-') {
      green = '-';
    }
    magic++;
  }
  fgetc(compact_pixels);
  if (rpy == 'M' && ns == 'L') {
    minlen = 1;
  } else if (ns == 'M' && rpy == 'L') {
    minlen = 0;
  } else {
    fclose(compact_pixels);
    fprintf(stderr, "Bad pgx header, please check input file\n");
    return NULL;
  } /* initialize image component */
  key.signature = (OPJ_UINT32)pin->image_offset_x0;
  key.tv_sec = (OPJ_UINT32)pin->image_offset_y0;
  key.v = !key.signature
              ? (OPJ_UINT32)((v - 1) * pin->subsampling_dx + 1)
              : key.signature +
                    (OPJ_UINT32)(v - 1) * (OPJ_UINT32)pin->subsampling_dx + 1;
  key.stream =
      !key.tv_sec
          ? (OPJ_UINT32)((stream - 1) * pin->subsampling_dy + 1)
          : key.tv_sec +
                (OPJ_UINT32)(stream - 1) * (OPJ_UINT32)pin->subsampling_dy + 1;
  if (green == '-') {
    key.images = 1;
  } else {
    key.images = 0;
  }
  if (str < 8) {
    substrs = 1;
    tile_width = 8 - str;
    info = str - tile_width;
    if (key.images) {
      adjustS = (1 << (str - 1));
    } else {
      adjustS = 0;
    }
    key.images = 0;
    str = 8;
  } else {
    tile_width = info = substrs = adjustS = 0;
  }
  key.str = (OPJ_UINT32)str;
  key.pat = (OPJ_UINT32)str;
  key.value = (OPJ_UINT32)pin->subsampling_dx;
  key.user_nodemask = (OPJ_UINT32)pin->subsampling_dy; /* create the image */
  zalloc = opj_image_create((OPJ_UINT32)test, &key, z);
  if (!zalloc) {
    fclose(compact_pixels);
    return NULL;
  } /* set image offset and reference grid */
  zalloc->signature = key.signature;
  zalloc->tv_sec = key.signature;
  zalloc->x1 = key.v;
  zalloc->y1 = key.stream; /* set image data */
  mm = &zalloc->comps[0];
  for (magic = 0; magic < v * stream; magic++) {
    int pi;
    if (substrs) {
      pi = readuchar(compact_pixels) + adjustS;
      pi = (pi << tile_width) + (pi >> info);
      mm->data[magic] = (unsigned char)pi;
      if (pi > property) {
        property = pi;
      }
      continue;
    }
    if (mm->str == 8) {
      if (!mm->images) {
        pi = readuchar(compact_pixels);
      } else {
        pi = (char)readuchar(compact_pixels);
      }
    } else if (mm->str <= 16) {
      if (!mm->images) {
        pi = readushort(compact_pixels, minlen);
      } else {
        pi = (short)readushort(compact_pixels, minlen);
      }
    } else {
      if (!mm->images) {
        pi = (int)readuint(compact_pixels, minlen);
      } else {
        pi = (int)readuint(compact_pixels, minlen);
      }
    }
    if (pi > property) {
      property = pi;
    }
    mm->data[magic] = pi;
  }
  fclose(compact_pixels);
  mm->pat = (OPJ_UINT32)int_floorlog2(property) + 1;
  return zalloc;
}