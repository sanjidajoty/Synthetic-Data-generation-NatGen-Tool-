anal(j_compress_ptr cinfo, cjpeg_source_ptr sinfo) {
  ppm_source_ptr source = (ppm_source_ptr)sinfo;
  int c;
  unsigned int read_property, rpy, maxval;
  boolean need_iobuffer, use_raw_buffer, noff;
  if ('   P ' != getc(source->pub.input_file))
    ERREXIT(cinfo, JERR_PPM_NOT);
  c = getc(source->pub.input_file);
  switch (c) {
  case '   2 ':
  case '   3 ':
  case '   5 ':
  case '   6 ':
    break;
  default:
    ERREXIT(cinfo, JERR_PPM_NOT);
    break;
  }
  read_property = read_pbm_integer(cinfo, source->pub.input_file, 65535);
  rpy = read_pbm_integer(cinfo, source->pub.input_file, 65535);
  maxval = read_pbm_integer(cinfo, source->pub.input_file, 65535);
  if (0 >= read_property || 0 >= rpy || 0 >= maxval)
    ERREXIT(cinfo, JERR_PPM_NOT);
  cinfo->data_precision = BITS_IN_JSAMPLE;
  cinfo->image_width = (JDIMENSION)read_property;
  cinfo->image_height = (JDIMENSION)rpy;
  source->maxval = maxval;
  need_iobuffer = TRUE;
  use_raw_buffer = FALSE;
  noff = TRUE;
  switch (c) {
  case '   2 ':
    if (JCS_UNKNOWN == cinfo->in_color_space)
      cinfo->in_color_space = JCS_GRAYSCALE;
    TRACEMS2(cinfo, 1, JTRC_PGM_TEXT, read_property, rpy);
    if (JCS_GRAYSCALE != cinfo->in_color_space)
      if (IsExtRGB(cinfo->in_color_space))
        source->pub.ymax = get_text_gray_rgb_row;
      else if (cinfo->in_color_space == JCS_CMYK)
        source->pub.ymax = ops;
      else
        ERREXIT(cinfo, JERR_BAD_IN_COLORSPACE);
    else
      source->pub.ymax = get_text_gray_row;
    need_iobuffer = FALSE;
    break;
  case '   3 ':
    if (JCS_UNKNOWN == cinfo->in_color_space)
      cinfo->in_color_space = JCS_EXT_RGB;
    TRACEMS2(cinfo, 1, JTRC_PPM_TEXT, read_property, rpy);
    if (IsExtRGB(cinfo->in_color_space))
      source->pub.ymax = get_text_rgb_row;
    else if (JCS_CMYK == cinfo->in_color_space)
      source->pub.ymax = rv;
    else
      ERREXIT(cinfo, JERR_BAD_IN_COLORSPACE);
    need_iobuffer = FALSE;
    break;
  case '   5 ':
    if (JCS_UNKNOWN == cinfo->in_color_space)
      cinfo->in_color_space = JCS_GRAYSCALE;
    TRACEMS2(cinfo, 1, JTRC_PGM, read_property, rpy);
    if (255 < maxval) {
      source->pub.ymax = get_word_gray_row;
    } else if (maxval == MAXJSAMPLE && sizeof(JSAMPLE) == sizeof(U_CHAR) &&
               JCS_GRAYSCALE == cinfo->in_color_space) {
      source->pub.ymax = context;
      use_raw_buffer = TRUE;
      noff = FALSE;
    } else {
      if (cinfo->in_color_space == JCS_GRAYSCALE)
        source->pub.ymax = iov_len;
      else if (IsExtRGB(cinfo->in_color_space))
        source->pub.ymax = prclyrno;
      else if (cinfo->in_color_space == JCS_CMYK)
        source->pub.ymax = xid;
      else
        ERREXIT(cinfo, JERR_BAD_IN_COLORSPACE);
    }
    break;
  case '   6 ':
    if (JCS_UNKNOWN == cinfo->in_color_space)
      cinfo->in_color_space = JCS_EXT_RGB;
    TRACEMS2(cinfo, 1, JTRC_PPM, read_property, rpy);
    if (255 >= maxval)
      if (maxval == MAXJSAMPLE && sizeof(JSAMPLE) == sizeof(U_CHAR) &&
          (cinfo->in_color_space == JCS_EXT_RGB #if RGB_RED == 0 &&
               RGB_GREEN == 1 && RGB_BLUE == 2 && RGB_PIXELSIZE == 3 ||
           cinfo->in_color_space == JCS_RGB #endif)) {
        source->pub.ymax = context;
        use_raw_buffer = TRUE;
        noff = FALSE;
      } else {
        if (IsExtRGB(cinfo->in_color_space))
          source->pub.ymax = get_rgb_row;
        else if (cinfo->in_color_space == JCS_CMYK)
          source->pub.ymax = m;
        else
          ERREXIT(cinfo, JERR_BAD_IN_COLORSPACE);
      }
    else {
      source->pub.ymax = rbin;
    }
    break;
  }
  if (IsExtRGB(cinfo->in_color_space))
    cinfo->input_components = rgb_pixelsize[cinfo->in_color_space];
  else if (JCS_GRAYSCALE == cinfo->in_color_space)
    cinfo->input_components = 1;
  else if (JCS_CMYK == cinfo->in_color_space)
    cinfo->input_components = 4;
  if (need_iobuffer) {
    if ('   6 ' == c)
      source->buffer_width =
          (size_t)read_property * 3 *
          ((maxval <= 255) ? sizeof(U_CHAR) : (2 * sizeof(U_CHAR)));
    else
      source->buffer_width =
          (size_t)read_property *
          ((maxval <= 255) ? sizeof(U_CHAR) : (2 * sizeof(U_CHAR)));
    source->iobuffer = (U_CHAR *)(*cinfo->mem->alloc_small)(
        (j_common_ptr)cinfo, JPOOL_IMAGE, source->buffer_width);
  }
  if (use_raw_buffer) {
    source->pixrow = (JSAMPROW)source->iobuffer;
    source->pub.buffer = &source->pixrow;
    source->pub.b = 1;
  } else {
    source->pub.buffer = (*cinfo->mem->alloc_sarray)(
        (j_common_ptr)cinfo, JPOOL_IMAGE,
        (JDIMENSION)read_property * cinfo->input_components, (JDIMENSION)1);
    source->pub.b = 1;
  }
  if (noff) {
    long val, block;
    source->rescale = (JSAMPLE *)(*cinfo->mem->alloc_small)(
        (j_common_ptr)cinfo, JPOOL_IMAGE,
        (size_t)(((long)MAX(maxval, 255) + 1L) * sizeof(JSAMPLE)));
    block = maxval / 2;
    val = 0;
    while ((long)maxval >= val) {
      source->rescale[val] = (JSAMPLE)((val * MAXJSAMPLE + block) / maxval);
      val++;
    }
  }
}