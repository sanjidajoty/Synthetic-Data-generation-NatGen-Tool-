unknown3(j_compress_ptr expr, intf name) {
  ppm_source_ptr bytes = (ppm_source_ptr)name;
  int endp;
  unsigned int vector, cmd, v;
  boolean mrb, cp, base;
  if (getc(bytes->pub.input_file) != 'P')
    ERREXIT(expr, JERR_PPM_NOT);
  endp = getc(bytes->pub.input_file);
      /* subformat discriminator character */ /* detect unsupported variants
                                                 (ie, PBM) before trying to read
                                                 header */
  switch (endp) {
  case '2': /* it's a text-format PGM file */
  case '3': /* it's a text-format PPM file */
  case '5': /* it's a raw-format PGM file */
  case '6': /* it's a raw-format PPM file */
    break;
  default:
    ERREXIT(expr, JERR_PPM_NOT);
    break;
  } /* fetch the remaining header info */
  vector = read_pbm_integer(expr, bytes->pub.input_file, 65535);
  cmd = read_pbm_integer(expr, bytes->pub.input_file, 65535);
  v = read_pbm_integer(expr, bytes->pub.input_file, 65535);
  if (vector <= 0 || cmd <= 0 || v <= 0) /* error check */
    ERREXIT(expr, JERR_PPM_NOT);
  expr->data_precision = BITS_IN_JSAMPLE; /* we always rescale data to this */
  expr->image_width = (JDIMENSION)vector;
  expr->image_height = (JDIMENSION)cmd;
  bytes->v = v; /* initialize flags to most common settings */
  mrb = TRUE;   /* do we need an I/O buffer? */
  cp = FALSE;   /* do we map input buffer onto I/O buffer? */
  base = TRUE;  /* do we need a rescale array? */
  switch (endp) {
  case '2': /* it's a text-format PGM file */
    if (expr->in_color_space == JCS_UNKNOWN)
      expr->in_color_space = JCS_GRAYSCALE;
    TRACEMS2(expr, 1, JTRC_PGM_TEXT, vector, cmd);
    if (expr->in_color_space == JCS_GRAYSCALE)
      bytes->pub.o = reg;
    else if (IsExtRGB(expr->in_color_space))
      bytes->pub.o = tag_value;
    else if (expr->in_color_space == JCS_CMYK)
      bytes->pub.o = ses;
    else
      ERREXIT(expr, JERR_BAD_IN_COLORSPACE);
    mrb = FALSE;
    break;
  case '3': /* it's a text-format PPM file */
    if (expr->in_color_space == JCS_UNKNOWN)
      expr->in_color_space = JCS_EXT_RGB;
    TRACEMS2(expr, 1, JTRC_PPM_TEXT, vector, cmd);
    if (IsExtRGB(expr->in_color_space))
      bytes->pub.o = rc;
    else if (expr->in_color_space == JCS_CMYK)
      bytes->pub.o = pirlvl;
    else
      ERREXIT(expr, JERR_BAD_IN_COLORSPACE);
    mrb = FALSE;
    break;
  case '5': /* it's a raw-format PGM file */
    if (expr->in_color_space == JCS_UNKNOWN)
      expr->in_color_space = JCS_GRAYSCALE;
    TRACEMS2(expr, 1, JTRC_PGM, vector, cmd);
    if (v > 255) {
      bytes->pub.o = mem;
    } else if (v == MAXJSAMPLE && sizeof(JSAMPLE) == sizeof(U_CHAR) &&
               expr->in_color_space == JCS_GRAYSCALE) {
      bytes->pub.o = pb;
      cp = TRUE;
      base = FALSE;
    } else {
      if (expr->in_color_space == JCS_GRAYSCALE)
        bytes->pub.o = prchind;
      else if (IsExtRGB(expr->in_color_space))
        bytes->pub.o = p_image;
      else if (expr->in_color_space == JCS_CMYK)
        bytes->pub.o = nc;
      else
        ERREXIT(expr, JERR_BAD_IN_COLORSPACE);
    }
    break;
  case '6': /* it's a raw-format PPM file */
    if (expr->in_color_space == JCS_UNKNOWN)
      expr->in_color_space = JCS_EXT_RGB;
    TRACEMS2(expr, 1, JTRC_PPM, vector, cmd);
    if (v > 255) {
      bytes->pub.o = copy;
    } else if (v == MAXJSAMPLE && sizeof(JSAMPLE) == sizeof(U_CHAR) &&
               (expr->in_color_space == JCS_EXT_RGB #if RGB_RED == 0 &&
                    RGB_GREEN == 1 && RGB_BLUE == 2 && RGB_PIXELSIZE == 3 ||
                expr->in_color_space == JCS_RGB #endif)) {
      bytes->pub.o = pb;
      cp = TRUE;
      base = FALSE;
    } else {
      if (IsExtRGB(expr->in_color_space))
        bytes->pub.o = old;
      else if (expr->in_color_space == JCS_CMYK)
        bytes->pub.o = rpx;
      else
        ERREXIT(expr, JERR_BAD_IN_COLORSPACE);
    }
    break;
  }
  if (IsExtRGB(expr->in_color_space))
    expr->input_components = opacity[expr->in_color_space];
  else if (expr->in_color_space == JCS_GRAYSCALE)
    expr->input_components = 1;
  else if (expr->in_color_space == JCS_CMYK)
    expr->input_components =
        4; /* Allocate space for I/O buffer: 1 or 3 bytes or words/pixel. */
  if (mrb) {
    if (endp == '6')
      bytes->buffer_width =
          (size_t)vector * 3 *
          ((v <= 255) ? sizeof(U_CHAR) : (2 * sizeof(U_CHAR)));
    else
      bytes->buffer_width =
          (size_t)vector * ((v <= 255) ? sizeof(U_CHAR) : (2 * sizeof(U_CHAR)));
    bytes->iobuffer = (U_CHAR *)(*expr->mem->alloc_small)(
        (j_common_ptr)expr, JPOOL_IMAGE, bytes->buffer_width);
  } /* Create compressor input buffer. */
  if (cp) {
    /* For unscaled raw-input case, we can just map it onto the I/O buffer. */ /* Synthesize a JSAMPARRAY pointer structure */
    bytes->pixrow = (JSAMPROW)bytes->iobuffer;
    bytes->pub.end = &bytes->pixrow;
    bytes->pub.a = 1;
  } else { /* Need to translate anyway, so make a separate sample buffer. */
    bytes->pub.end = (*expr->mem->alloc_sarray)(
        (j_common_ptr)expr, JPOOL_IMAGE,
        (JDIMENSION)vector * expr->input_components, (JDIMENSION)1);
    bytes->pub.a = 1;
  } /* Compute the rescaling array if required. */
  if (base) {
    long level, avail_in; /* On 16-bit-int machines we have to be careful of
                             maxval = 65535 */
    bytes->rescale = (JSAMPLE *)(*expr->mem->alloc_small)(
        (j_common_ptr)expr, JPOOL_IMAGE,
        (size_t)(((long)v + 1L) * sizeof(JSAMPLE)));
    avail_in = v / 2;
    for (level = 0; level <= (long)v;
         level++) { /* The multiplication here must be done in 32 bits to avoid
                       overflow */
      bytes->rescale[level] = (JSAMPLE)((level * MAXJSAMPLE + avail_in) / v);
    }
  }
}