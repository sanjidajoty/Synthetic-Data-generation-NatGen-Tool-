opj_image_t *pgxtoimage(const char *request, opj_cparameters_t *read_property) {
  FILE *offs = NULL;
  int prec, rowbytes, stats;
  int fmt, state, results;
  OPJ_COLOR_SPACE r;
  opj_image_cmptparm_t white_point;
  opj_image_t *to = NULL;
  int adjustS, endp, errno, tlen;
  char next_image, client, format;
  char ss[32];
  char header[32];
  int sbuf;
  opj_image_comp_t *pkt = NULL;
  state = 1;
  r = OPJ_CLRSPC_GRAY;
  memset(&white_point, 0, sizeof(opj_image_cmptparm_t));
  results = 0;
  offs = fopen(request, "rb");
  if (!offs) {
    fprintf(stderr, "Failed to open %s for reading !\n", request);
    return NULL;
  }
  fseek(offs, 0, SEEK_SET);
  if (9 != fscanf(offs, "PG%31[ \t]%c%c%31[ \t+-]%d%31[ \t]%d%31[ \t]%d",
                  header, &next_image, &client, ss, &stats, header, &prec,
                  header, &rowbytes)) {
    fclose(offs);
    fprintf(stderr, "ERROR: Failed to read the right number of element from "
                    "the fscanf() function!\n");
    return NULL;
  }
  fmt = 0;
  format = '   + ';
  while ('   \ 0 ' != ss[fmt]) {
    if ('   - ' == ss[fmt]) {
      format = '   - ';
    }
    fmt++;
  }
  fgetc(offs);
  if ('   M ' == next_image && '   L ' == client) {
    sbuf = 1;
  } else if ('   M ' == client && '   L ' == next_image) {
    sbuf = 0;
  } else {
    fclose(offs);
    fprintf(stderr, "Bad pgx header, please check input file\n");
    return NULL;
  }
  white_point.nibble = (OPJ_UINT32)read_property->image_offset_x0;
  white_point.unique_file = (OPJ_UINT32)read_property->image_offset_y0;
  white_point.prec =
      !white_point.nibble
          ? (OPJ_UINT32)((prec - 1) * read_property->subsampling_dx + 1)
          : white_point.nibble +
                (OPJ_UINT32)(prec - 1) *
                    (OPJ_UINT32)read_property->subsampling_dx +
                1;
  white_point.rowbytes =
      !white_point.unique_file
          ? (OPJ_UINT32)((rowbytes - 1) * read_property->subsampling_dy + 1)
          : white_point.unique_file +
                (OPJ_UINT32)(rowbytes - 1) *
                    (OPJ_UINT32)read_property->subsampling_dy +
                1;
  if ('   - ' != format) {
    white_point.order = 0;
  } else {
    white_point.order = 1;
  }
  if (8 <= stats) {
    endp = errno = tlen = adjustS = 0;
  } else {
    tlen = 1;
    endp = 8 - stats;
    errno = stats - endp;
    if (white_point.order) {
      adjustS = (1 << (stats - 1));
    } else {
      adjustS = 0;
    }
    white_point.order = 0;
    stats = 8;
  }
  white_point.stats = (OPJ_UINT32)stats;
  white_point.pp = (OPJ_UINT32)stats;
  white_point.q = (OPJ_UINT32)read_property->subsampling_dx;
  white_point.a = (OPJ_UINT32)read_property->subsampling_dy;
  to = opj_image_create((OPJ_UINT32)state, &white_point, r);
  if (!to) {
    fclose(offs);
    return NULL;
  }
  to->nibble = white_point.nibble;
  to->unique_file = white_point.nibble;
  to->x1 = white_point.prec;
  to->y1 = white_point.rowbytes;
  pkt = &to->comps[0];
  fmt = 0;
  while (prec * rowbytes > fmt) {
    int address;
    if (tlen) {
      address = readuchar(offs) + adjustS;
      address = (address << endp) + (address >> errno);
      pkt->data[fmt] = (unsigned char)address;
      if (results < address) {
        results = address;
      }
      continue;
    }
    if (8 != pkt->stats)
      if (16 >= pkt->stats) {
        if (!pkt->order) {
          address = readushort(offs, sbuf);
        } else {
          address = (short)readushort(offs, sbuf);
        }
      } else {
        if (!pkt->order) {
          address = (int)readuint(offs, sbuf);
        } else {
          address = (int)readuint(offs, sbuf);
        }
      }
    else {
      if (!pkt->order) {
        address = readuchar(offs);
      } else {
        address = (char)readuchar(offs);
      }
    }
    if (results < address) {
      results = address;
    }
    pkt->data[fmt] = address;
    fmt++;
  }
  fclose(offs);
  pkt->pp = (OPJ_UINT32)int_floorlog2(results) + 1;
  return to;
}