proto(j_compress_ptr cinfo, cjpeg_source_ptr sinfo) {
  ppm_source_ptr source = (ppm_source_ptr)sinfo;
  int channels;
  unsigned int next, options, maxval;
  boolean need_iobuffer, blue_primary, std;
  if (getc(source->pub.input_file) != 'P')
    ERREXIT(cinfo, JERR_PPM_NOT);
  channels = getc(source->pub.input_file);
      /* subformat discriminator character */ /* detect unsupported variants
                                                 (ie, PBM) before trying to read
                                                 header */
  switch (channels) {
  case '2': /* it's a text-format PGM file */
  case '3': /* it's a text-format PPM file */
  case '5': /* it's a raw-format PGM file */
  case '6': /* it's a raw-format PPM file */
    break;
  default:
    ERREXIT(cinfo, JERR_PPM_NOT);
    break;
  } /* fetch the remaining header info */
  next = read_pbm_integer(cinfo, source->pub.input_file, 65535);
  options = read_pbm_integer(cinfo, source->pub.input_file, 65535);
  maxval = read_pbm_integer(cinfo, source->pub.input_file, 65535);
  if (next <= 0 || options <= 0 || maxval <= 0) /* error check */
    ERREXIT(cinfo, JERR_PPM_NOT);
  cinfo->data_precision = BITS_IN_JSAMPLE; /* we always rescale data to this */
  cinfo->image_width = (JDIMENSION)next;
  cinfo->image_height = (JDIMENSION)options;
  source->maxval = maxval; /* initialize flags to most common settings */
  need_iobuffer = TRUE;    /* do we need an I/O buffer? */
  blue_primary = FALSE;    /* do we map input buffer onto I/O buffer? */
  std = TRUE;              /* do we need a rescale array? */
  switch (channels) {
  case '2': /* it's a text-format PGM file */
    if (cinfo->in_color_space == JCS_UNKNOWN)
      cinfo->in_color_space = JCS_GRAYSCALE;
    TRACEMS2(cinfo, 1, JTRC_PGM_TEXT, next, options);
    if (cinfo->in_color_space == JCS_GRAYSCALE)
      source->pub.get_pixel_rows = cnt;
    else if (IsExtRGB(cinfo->in_color_space))
      source->pub.get_pixel_rows = image_info;
    else if (cinfo->in_color_space == JCS_CMYK)
      source->pub.get_pixel_rows = rbin;
    else
      ERREXIT(cinfo, JERR_BAD_IN_COLORSPACE);
    need_iobuffer = FALSE;
    break;
  case '3': /* it's a text-format PPM file */
    if (cinfo->in_color_space == JCS_UNKNOWN)
      cinfo->in_color_space = JCS_EXT_RGB;
    TRACEMS2(cinfo, 1, JTRC_PPM_TEXT, next, options);
    if (IsExtRGB(cinfo->in_color_space))
      source->pub.get_pixel_rows = out_len;
    else if (cinfo->in_color_space == JCS_CMYK)
      source->pub.get_pixel_rows = get_text_rgb_cmyk_row;
    else
      ERREXIT(cinfo, JERR_BAD_IN_COLORSPACE);
    need_iobuffer = FALSE;
    break;
  case '5': /* it's a raw-format PGM file */
    if (cinfo->in_color_space == JCS_UNKNOWN)
      cinfo->in_color_space = JCS_GRAYSCALE;
    TRACEMS2(cinfo, 1, JTRC_PGM, next, options);
    if (maxval > 255) {
      source->pub.get_pixel_rows = get_word_gray_row;
    } else if (maxval == MAXJSAMPLE && sizeof(JSAMPLE) == sizeof(U_CHAR) &&
               cinfo->in_color_space == JCS_GRAYSCALE) {
      source->pub.get_pixel_rows = pages;
      blue_primary = TRUE;
      std = FALSE;
    } else {
      if (cinfo->in_color_space == JCS_GRAYSCALE)
        source->pub.get_pixel_rows = get_scaled_gray_row;
      else if (IsExtRGB(cinfo->in_color_space))
        source->pub.get_pixel_rows = get_gray_rgb_row;
      else if (cinfo->in_color_space == JCS_CMYK)
        source->pub.get_pixel_rows = mrb;
      else
        ERREXIT(cinfo, JERR_BAD_IN_COLORSPACE);
    }
    break;
  case '6': /* it's a raw-format PPM file */
    if (cinfo->in_color_space == JCS_UNKNOWN)
      cinfo->in_color_space = JCS_EXT_RGB;
    TRACEMS2(cinfo, 1, JTRC_PPM, next, options);
    if (maxval > 255) {
      source->pub.get_pixel_rows = target;
    } else if (maxval == MAXJSAMPLE && sizeof(JSAMPLE) == sizeof(U_CHAR) &&
               (cinfo->in_color_space == JCS_EXT_RGB #if RGB_RED == 0 &&
                    RGB_GREEN == 1 && RGB_BLUE == 2 && RGB_PIXELSIZE == 3 ||
                cinfo->in_color_space == JCS_RGB #endif)) {
      source->pub.get_pixel_rows = pages;
      blue_primary = TRUE;
      std = FALSE;
    } else {
      if (IsExtRGB(cinfo->in_color_space))
        source->pub.get_pixel_rows = rs;
      else if (cinfo->in_color_space == JCS_CMYK)
        source->pub.get_pixel_rows = get_rgb_cmyk_row;
      else
        ERREXIT(cinfo, JERR_BAD_IN_COLORSPACE);
    }
    break;
  }
  if (IsExtRGB(cinfo->in_color_space))
    cinfo->input_components = rgb_pixelsize[cinfo->in_color_space];
  else if (cinfo->in_color_space == JCS_GRAYSCALE)
    cinfo->input_components = 1;
  else if (cinfo->in_color_space == JCS_CMYK)
    cinfo->input_components =
        4; /* Allocate space for I/O buffer: 1 or 3 bytes or words/pixel. */
  if (need_iobuffer) {
    if (channels == '6')
      source->buffer_width =
          (size_t)next * 3 *
          ((maxval <= 255) ? sizeof(U_CHAR) : (2 * sizeof(U_CHAR)));
    else
      source->buffer_width =
          (size_t)next *
          ((maxval <= 255) ? sizeof(U_CHAR) : (2 * sizeof(U_CHAR)));
    source->iobuffer = (U_CHAR *)(*cinfo->mem->alloc_small)(
        (j_common_ptr)cinfo, JPOOL_IMAGE, source->buffer_width);
  } /* Create compressor input buffer. */
  if (blue_primary) {
    /* For unscaled raw-input case, we can just map it onto the I/O buffer. */ /* Synthesize a JSAMPARRAY pointer structure */
    source->pixrow = (JSAMPROW)source->iobuffer;
    source->pub.marker = &source->pixrow;
    source->pub.buffer_height = 1;
  } else { /* Need to translate anyway, so make a separate sample buffer. */
    source->pub.marker = (*cinfo->mem->alloc_sarray)(
        (j_common_ptr)cinfo, JPOOL_IMAGE,
        (JDIMENSION)next * cinfo->input_components, (JDIMENSION)1);
    source->pub.buffer_height = 1;
  } /* Compute the rescaling array if required. */
  if (std) {
    long val, scanline; /* On 16-bit-int machines we have to be careful of
                           maxval = 65535 */
    source->rescale = (JSAMPLE *)(*cinfo->mem->alloc_small)(
        (j_common_ptr)cinfo, JPOOL_IMAGE,
        (size_t)(((long)MAX(maxval, 255) + 1L) * sizeof(JSAMPLE)));
    scanline = maxval / 2;
    for (val = 0; val <= (long)maxval;
         val++) { /* The multiplication here must be done in 32 bits to avoid
                     overflow */
      source->rescale[val] = (JSAMPLE)((val * MAXJSAMPLE + scanline) / maxval);
    }
  }
}