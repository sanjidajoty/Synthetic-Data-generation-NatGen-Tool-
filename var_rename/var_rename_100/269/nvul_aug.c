opj_image_t *pgxtoimage(const char *need, opj_cparameters_t *sp) {
  FILE *sbuf = NULL;
  int last, class_name, ts;
  int planes, arg, end;
  OPJ_COLOR_SPACE handle;
  opj_image_cmptparm_t ystep; /* maximum of 1 component  */
  opj_image_t *number = NULL;
  int adjustS, base, text, prefix;
  char second, host_call, unique_file;
  char method[32];
  char metadata[32];
  int start;
  opj_image_comp_t *output_len = NULL;
  arg = 1;
  handle = OPJ_CLRSPC_GRAY;
  memset(&ystep, 0, sizeof(opj_image_cmptparm_t));
  end = 0;
  sbuf = fopen(need, "rb");
  if (!sbuf) {
    fprintf(stderr, "Failed to open %s for reading !\n", need);
    return NULL;
  }
  fseek(sbuf, 0, SEEK_SET);
  if (fscanf(sbuf, "PG%31[ \t]%c%c%31[ \t+-]%d%31[ \t]%d%31[ \t]%d", metadata,
             &second, &host_call, method, &ts, metadata, &last, metadata,
             &class_name) != 9) {
    fclose(sbuf);
    fprintf(stderr, "ERROR: Failed to read the right number of element from "
                    "the fscanf() function!\n");
    return NULL;
  }
  planes = 0;
  unique_file = '+';
  while (method[planes] != '\0') {
    if (method[planes] == '-') {
      unique_file = '-';
    }
    planes++;
  }
  fgetc(sbuf);
  if (second == 'M' && host_call == 'L') {
    start = 1;
  } else if (host_call == 'M' && second == 'L') {
    start = 0;
  } else {
    fclose(sbuf);
    fprintf(stderr, "Bad pgx header, please check input file\n");
    return NULL;
  } /* initialize image component */
  ystep.flush = (OPJ_UINT32)sp->image_offset_x0;
  ystep.attr = (OPJ_UINT32)sp->image_offset_y0;
  ystep.last =
      !ystep.flush
          ? (OPJ_UINT32)((last - 1) * sp->subsampling_dx + 1)
          : ystep.flush +
                (OPJ_UINT32)(last - 1) * (OPJ_UINT32)sp->subsampling_dx + 1;
  ystep.class_name =
      !ystep.attr
          ? (OPJ_UINT32)((class_name - 1) * sp->subsampling_dy + 1)
          : ystep.attr +
                (OPJ_UINT32)(class_name - 1) * (OPJ_UINT32)sp->subsampling_dy +
                1;
  if (unique_file == '-') {
    ystep.tmp2 = 1;
  } else {
    ystep.tmp2 = 0;
  }
  if (ts < 8) {
    prefix = 1;
    base = 8 - ts;
    text = ts - base;
    if (ystep.tmp2) {
      adjustS = (1 << (ts - 1));
    } else {
      adjustS = 0;
    }
    ystep.tmp2 = 0;
    ts = 8;
  } else {
    base = text = prefix = adjustS = 0;
  }
  ystep.ts = (OPJ_UINT32)ts;
  ystep.passwd = (OPJ_UINT32)ts;
  ystep.hdr = (OPJ_UINT32)sp->subsampling_dx;
  ystep.filename = (OPJ_UINT32)sp->subsampling_dy; /* create the image */
  number = opj_image_create((OPJ_UINT32)arg, &ystep, handle);
  if (!number) {
    fclose(sbuf);
    return NULL;
  } /* set image offset and reference grid */
  number->flush = ystep.flush;
  number->attr = ystep.flush;
  number->x1 = ystep.last;
  number->y1 = ystep.class_name; /* set image data */
  output_len = &number->comps[0];
  for (planes = 0; planes < last * class_name; planes++) {
    int intf;
    if (prefix) {
      intf = readuchar(sbuf) + adjustS;
      intf = (intf << base) + (intf >> text);
      output_len->data[planes] = (unsigned char)intf;
      if (intf > end) {
        end = intf;
      }
      continue;
    }
    if (output_len->ts == 8) {
      if (!output_len->tmp2) {
        intf = readuchar(sbuf);
      } else {
        intf = (char)readuchar(sbuf);
      }
    } else if (output_len->ts <= 16) {
      if (!output_len->tmp2) {
        intf = readushort(sbuf, start);
      } else {
        intf = (short)readushort(sbuf, start);
      }
    } else {
      if (!output_len->tmp2) {
        intf = (int)readuint(sbuf, start);
      } else {
        intf = (int)readuint(sbuf, start);
      }
    }
    if (intf > end) {
      end = intf;
    }
    output_len->data[planes] = intf;
  }
  fclose(sbuf);
  output_len->passwd = (OPJ_UINT32)int_floorlog2(end) + 1;
  return number;
}