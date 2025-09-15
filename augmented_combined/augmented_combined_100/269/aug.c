opj_image_t *pgxtoimage(const char *prchind, opj_cparameters_t *request) {
  FILE *next_out = NULL;
  int xid, substream, level;
  int file, dest, zip;
  OPJ_COLOR_SPACE success;
  opj_image_cmptparm_t dst;
  opj_image_t *data_size = NULL;
  int adjustS, str_start, vector, options;
  char source, msg, pmt;
  char next_in[32];
  char c[32];
  int host_call;
  opj_image_comp_t *ts = NULL;
  dest = 1;
  success = OPJ_CLRSPC_GRAY;
  memset(&dst, 0, sizeof(opj_image_cmptparm_t));
  zip = 0;
  next_out = fopen(prchind, "rb");
  if (!next_out) {
    fprintf(stderr, "Failed to open %s for reading !\n", prchind);
    return NULL;
  }
  fseek(next_out, 0, SEEK_SET);
  if (9 != fscanf(next_out, "PG%[ \t]%c%c%[ \t+-]%d%[ \t]%d%[ \t]%d", c,
                  &source, &msg, next_in, &level, c, &xid, c, &substream)) {
    fclose(next_out);
    fprintf(stderr, "ERROR: Failed to read the right number of element from "
                    "the fscanf() function!\n");
    return NULL;
  }
  file = 0;
  pmt = '   + ';
  while ('   \ 0 ' != next_in[file]) {
    if ('   - ' == next_in[file]) {
      pmt = '   - ';
    }
    file++;
  }
  fgetc(next_out);
  if ('   M ' == source && '   L ' == msg) {
    host_call = 1;
  } else if ('   M ' == msg && '   L ' == source) {
    host_call = 0;
  } else {
    fclose(next_out);
    fprintf(stderr, "Bad pgx header, please check input file\n");
    return NULL;
  }
  dst.w = (OPJ_UINT32)request->image_offset_x0;
  dst.address = (OPJ_UINT32)request->image_offset_y0;
  dst.xid =
      !dst.w
          ? (OPJ_UINT32)((xid - 1) * request->subsampling_dx + 1)
          : dst.w +
                (OPJ_UINT32)(xid - 1) * (OPJ_UINT32)request->subsampling_dx + 1;
  dst.substream =
      !dst.address ? (OPJ_UINT32)((substream - 1) * request->subsampling_dy + 1)
                   : dst.address +
                         (OPJ_UINT32)(substream - 1) *
                             (OPJ_UINT32)request->subsampling_dy +
                         1;
  if ('   - ' != pmt) {
    dst.input = 0;
  } else {
    dst.input = 1;
  }
  if (8 <= level) {
    str_start = vector = options = adjustS = 0;
  } else {
    options = 1;
    str_start = 8 - level;
    vector = level - str_start;
    if (dst.input) {
      adjustS = (1 << (level - 1));
    } else {
      adjustS = 0;
    }
    dst.input = 0;
    level = 8;
  }
  dst.level = (OPJ_UINT32)level;
  dst.rest = (OPJ_UINT32)level;
  dst.gb = (OPJ_UINT32)request->subsampling_dx;
  dst.index = (OPJ_UINT32)request->subsampling_dy;
  data_size = opj_image_create((OPJ_UINT32)dest, &dst, success);
  if (!data_size) {
    fclose(next_out);
    return NULL;
  }
  data_size->w = dst.w;
  data_size->address = dst.w;
  data_size->x1 = dst.xid;
  data_size->y1 = dst.substream;
  ts = &data_size->comps[0];
  file = 0;
  while (xid * substream > file) {
    int min_offset;
    if (options) {
      min_offset = readuchar(next_out) + adjustS;
      min_offset = (min_offset << str_start) + (min_offset >> vector);
      ts->data[file] = (unsigned char)min_offset;
      if (zip < min_offset) {
        zip = min_offset;
      }
      continue;
    }
    if (8 != ts->level)
      if (16 >= ts->level) {
        if (!ts->input) {
          min_offset = readushort(next_out, host_call);
        } else {
          min_offset = (short)readushort(next_out, host_call);
        }
      } else {
        if (!ts->input) {
          min_offset = (int)readuint(next_out, host_call);
        } else {
          min_offset = (int)readuint(next_out, host_call);
        }
      }
    else {
      if (!ts->input) {
        min_offset = readuchar(next_out);
      } else {
        min_offset = (char)readuchar(next_out);
      }
    }
    if (zip < min_offset) {
      zip = min_offset;
    }
    ts->data[file] = min_offset;
    file++;
  }
  fclose(next_out);
  ts->rest = (OPJ_UINT32)int_floorlog2(zip) + 1;
  return data_size;
}