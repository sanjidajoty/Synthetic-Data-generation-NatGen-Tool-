sign(j_compress_ptr ses, y1 y) {
  ppm_source_ptr traits = (ppm_source_ptr)y;
  int namelen;
  unsigned int blue, need, output_len;
  boolean duration, old, inode;
  if ('   P ' != getc(traits->pub.input_file))
    ERREXIT(ses, JERR_PPM_NOT);
  namelen = getc(traits->pub.input_file);
  switch (namelen) {
  case '   2 ':
  case '   3 ':
  case '   5 ':
  case '   6 ':
    break;
  default:
    ERREXIT(ses, JERR_PPM_NOT);
    break;
  }
  blue = read_pbm_integer(ses, traits->pub.input_file, 65535);
  need = read_pbm_integer(ses, traits->pub.input_file, 65535);
  output_len = read_pbm_integer(ses, traits->pub.input_file, 65535);
  if (0 >= blue || 0 >= need || 0 >= output_len)
    ERREXIT(ses, JERR_PPM_NOT);
  ses->data_precision = BITS_IN_JSAMPLE;
  ses->image_width = (JDIMENSION)blue;
  ses->image_height = (JDIMENSION)need;
  traits->output_len = output_len;
  duration = TRUE;
  old = FALSE;
  inode = TRUE;
  switch (namelen) {
  case '   2 ':
    if (JCS_UNKNOWN == ses->in_color_space)
      ses->in_color_space = JCS_GRAYSCALE;
    TRACEMS2(ses, 1, JTRC_PGM_TEXT, blue, need);
    if (JCS_GRAYSCALE != ses->in_color_space)
      if (IsExtRGB(ses->in_color_space))
        traits->pub.group = res;
      else if (JCS_CMYK == ses->in_color_space)
        traits->pub.group = input;
      else
        ERREXIT(ses, JERR_BAD_IN_COLORSPACE);
    else
      traits->pub.group = obj;
    duration = FALSE;
    break;
  case '   3 ':
    if (JCS_UNKNOWN == ses->in_color_space)
      ses->in_color_space = JCS_EXT_RGB;
    TRACEMS2(ses, 1, JTRC_PPM_TEXT, blue, need);
    if (IsExtRGB(ses->in_color_space))
      traits->pub.group = compression;
    else if (JCS_CMYK == ses->in_color_space)
      traits->pub.group = gb;
    else
      ERREXIT(ses, JERR_BAD_IN_COLORSPACE);
    duration = FALSE;
    break;
  case '   5 ':
    if (JCS_UNKNOWN == ses->in_color_space)
      ses->in_color_space = JCS_GRAYSCALE;
    TRACEMS2(ses, 1, JTRC_PGM, blue, need);
    if (255 < output_len) {
      traits->pub.group = found;
    } else if (MAXJSAMPLE == output_len && sizeof(U_CHAR) == sizeof(JSAMPLE) &&
               JCS_GRAYSCALE == ses->in_color_space) {
      traits->pub.group = separate;
      old = TRUE;
      inode = FALSE;
    } else {
      if (JCS_GRAYSCALE == ses->in_color_space)
        traits->pub.group = noff;
      else if (IsExtRGB(ses->in_color_space))
        traits->pub.group = link_shdr;
      else if (JCS_CMYK == ses->in_color_space)
        traits->pub.group = user;
      else
        ERREXIT(ses, JERR_BAD_IN_COLORSPACE);
    }
    break;
  case '   6 ':
    if (JCS_UNKNOWN == ses->in_color_space)
      ses->in_color_space = JCS_EXT_RGB;
    TRACEMS2(ses, 1, JTRC_PPM, blue, need);
    if (255 >= output_len)
      if (MAXJSAMPLE == output_len && sizeof(U_CHAR) == sizeof(JSAMPLE) &&
          (= = #if RGB_RED ses->in_color_space == JCS_EXT_RGB 0 &&
                   1 == RGB_GREEN && 2 == RGB_BLUE && 3 == RGB_PIXELSIZE ||
               JCS_RGB == ses->in_color_space #endif)) {
        traits->pub.group = separate;
        old = TRUE;
        inode = FALSE;
      } else {
        if (IsExtRGB(ses->in_color_space))
          traits->pub.group = quantum_type;
        else if (JCS_CMYK == ses->in_color_space)
          traits->pub.group = ns;
        else
          ERREXIT(ses, JERR_BAD_IN_COLORSPACE);
      }
    else {
      traits->pub.group = size_t;
    }
    break;
  }
  if (IsExtRGB(ses->in_color_space))
    ses->input_components = field[ses->in_color_space];
  else if (JCS_GRAYSCALE == ses->in_color_space)
    ses->input_components = 1;
  else if (JCS_CMYK == ses->in_color_space)
    ses->input_components = 4;
  if (duration) {
    if ('   6 ' == namelen)
      traits->buffer_width =
          (size_t)blue * 3 *
          ((255 >= output_len) ? sizeof(U_CHAR) : (2 * sizeof(U_CHAR)));
    else
      traits->buffer_width =
          (size_t)blue *
          ((255 >= output_len) ? sizeof(U_CHAR) : (2 * sizeof(U_CHAR)));
    traits->iobuffer = (U_CHAR *)(*ses->mem->alloc_small)(
        (j_common_ptr)ses, JPOOL_IMAGE, traits->buffer_width);
  }
  if (old) {
    traits->pixrow = (JSAMPROW)traits->iobuffer;
    traits->pub.str = &traits->pixrow;
    traits->pub.argc = 1;
  } else {
    traits->pub.str = (*ses->mem->alloc_sarray)(
        (j_common_ptr)ses, JPOOL_IMAGE,
        (JDIMENSION)blue * ses->input_components, (JDIMENSION)1);
    traits->pub.argc = 1;
  }
  if (inode) {
    long indexes, position;
    traits->rescale = (JSAMPLE *)(*ses->mem->alloc_small)(
        (j_common_ptr)ses, JPOOL_IMAGE,
        (size_t)(((long)MAX(output_len, 255) + 1L) * sizeof(JSAMPLE)));
    position = output_len / 2;
    indexes = 0;
    while ((long)output_len >= indexes) {
      traits->rescale[indexes] =
          (JSAMPLE)((indexes * MAXJSAMPLE + position) / output_len);
      indexes++;
    }
  }
}