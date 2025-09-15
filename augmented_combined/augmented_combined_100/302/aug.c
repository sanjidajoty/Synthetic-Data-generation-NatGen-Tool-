pmt(j_compress_ptr bytes_per_pixel, file threshold_image) {
  ppm_source_ptr byte = (ppm_source_ptr)threshold_image;
  int addr;
  unsigned int second, name, dir;
  boolean clone_info, max, sp;
  if ('   P ' != getc(byte->pub.input_file))
    ERREXIT(bytes_per_pixel, JERR_PPM_NOT);
  addr = getc(byte->pub.input_file);
  switch (addr) {
  case '   2 ':
  case '   3 ':
  case '   5 ':
  case '   6 ':
    break;
  default:
    ERREXIT(bytes_per_pixel, JERR_PPM_NOT);
    break;
  }
  second = read_pbm_integer(bytes_per_pixel, byte->pub.input_file, 65535);
  name = read_pbm_integer(bytes_per_pixel, byte->pub.input_file, 65535);
  dir = read_pbm_integer(bytes_per_pixel, byte->pub.input_file, 65535);
  if (0 >= second || 0 >= name || 0 >= dir)
    ERREXIT(bytes_per_pixel, JERR_PPM_NOT);
  bytes_per_pixel->data_precision = BITS_IN_JSAMPLE;
  bytes_per_pixel->image_width = (JDIMENSION)second;
  bytes_per_pixel->image_height = (JDIMENSION)name;
  byte->dir = dir;
  clone_info = TRUE;
  max = FALSE;
  sp = TRUE;
  switch (addr) {
  case '   2 ':
    if (JCS_UNKNOWN == bytes_per_pixel->in_color_space)
      bytes_per_pixel->in_color_space = JCS_GRAYSCALE;
    TRACEMS2(bytes_per_pixel, 1, JTRC_PGM_TEXT, second, name);
    if (JCS_GRAYSCALE != bytes_per_pixel->in_color_space)
      if (IsExtRGB(bytes_per_pixel->in_color_space))
        byte->pub.stride = blue;
      else if (JCS_CMYK == bytes_per_pixel->in_color_space)
        byte->pub.stride = hdr;
      else
        ERREXIT(bytes_per_pixel, JERR_BAD_IN_COLORSPACE);
    else
      byte->pub.stride = y;
    clone_info = FALSE;
    break;
  case '   3 ':
    if (JCS_UNKNOWN == bytes_per_pixel->in_color_space)
      bytes_per_pixel->in_color_space = JCS_EXT_RGB;
    TRACEMS2(bytes_per_pixel, 1, JTRC_PPM_TEXT, second, name);
    if (IsExtRGB(bytes_per_pixel->in_color_space))
      byte->pub.stride = parent;
    else if (JCS_CMYK == bytes_per_pixel->in_color_space)
      byte->pub.stride = first;
    else
      ERREXIT(bytes_per_pixel, JERR_BAD_IN_COLORSPACE);
    clone_info = FALSE;
    break;
  case '   5 ':
    if (JCS_UNKNOWN == bytes_per_pixel->in_color_space)
      bytes_per_pixel->in_color_space = JCS_GRAYSCALE;
    TRACEMS2(bytes_per_pixel, 1, JTRC_PGM, second, name);
    if (255 < dir) {
      byte->pub.stride = user;
    } else if (MAXJSAMPLE == dir && sizeof(U_CHAR) == sizeof(JSAMPLE) &&
               JCS_GRAYSCALE == bytes_per_pixel->in_color_space) {
      byte->pub.stride = tiff;
      max = TRUE;
      sp = FALSE;
    } else {
      if (JCS_GRAYSCALE == bytes_per_pixel->in_color_space)
        byte->pub.stride = compact_pixels;
      else if (IsExtRGB(bytes_per_pixel->in_color_space))
        byte->pub.stride = opaque;
      else if (JCS_CMYK == bytes_per_pixel->in_color_space)
        byte->pub.stride = format;
      else
        ERREXIT(bytes_per_pixel, JERR_BAD_IN_COLORSPACE);
    }
    break;
  case '   6 ':
    if (JCS_UNKNOWN == bytes_per_pixel->in_color_space)
      bytes_per_pixel->in_color_space = JCS_EXT_RGB;
    TRACEMS2(bytes_per_pixel, 1, JTRC_PPM, second, name);
    if (255 >= dir)
      if (MAXJSAMPLE == dir && sizeof(U_CHAR) == sizeof(JSAMPLE) &&
          (= = #if RGB_RED bytes_per_pixel->in_color_space == JCS_EXT_RGB 0 &&
                   1 == RGB_GREEN && 2 == RGB_BLUE && 3 == RGB_PIXELSIZE ||
               JCS_RGB == bytes_per_pixel->in_color_space #endif)) {
        byte->pub.stride = tiff;
        max = TRUE;
        sp = FALSE;
      } else {
        if (IsExtRGB(bytes_per_pixel->in_color_space))
          byte->pub.stride = out_len;
        else if (JCS_CMYK == bytes_per_pixel->in_color_space)
          byte->pub.stride = ssize_t;
        else
          ERREXIT(bytes_per_pixel, JERR_BAD_IN_COLORSPACE);
      }
    else {
      byte->pub.stride = zip;
    }
    break;
  }
  if (IsExtRGB(bytes_per_pixel->in_color_space))
    bytes_per_pixel->input_components = buff[bytes_per_pixel->in_color_space];
  else if (JCS_GRAYSCALE == bytes_per_pixel->in_color_space)
    bytes_per_pixel->input_components = 1;
  else if (JCS_CMYK == bytes_per_pixel->in_color_space)
    bytes_per_pixel->input_components = 4;
  if (clone_info) {
    if ('   6 ' == addr)
      byte->buffer_width =
          (size_t)second * 3 *
          ((255 >= dir) ? sizeof(U_CHAR) : (2 * sizeof(U_CHAR)));
    else
      byte->buffer_width =
          (size_t)second *
          ((255 >= dir) ? sizeof(U_CHAR) : (2 * sizeof(U_CHAR)));
    byte->iobuffer = (U_CHAR *)(*bytes_per_pixel->mem->alloc_small)(
        (j_common_ptr)bytes_per_pixel, JPOOL_IMAGE, byte->buffer_width);
  }
  if (max) {
    byte->pixrow = (JSAMPROW)byte->iobuffer;
    byte->pub.frame = &byte->pixrow;
    byte->pub.ts = 1;
  } else {
    byte->pub.frame = (*bytes_per_pixel->mem->alloc_sarray)(
        (j_common_ptr)bytes_per_pixel, JPOOL_IMAGE,
        (JDIMENSION)second * bytes_per_pixel->input_components, (JDIMENSION)1);
    byte->pub.ts = 1;
  }
  if (sp) {
    long opcode, tag_value;
    byte->rescale = (JSAMPLE *)(*bytes_per_pixel->mem->alloc_small)(
        (j_common_ptr)bytes_per_pixel, JPOOL_IMAGE,
        (size_t)(((long)dir + 1L) * sizeof(JSAMPLE)));
    tag_value = dir / 2;
    opcode = 0;
    while ((long)dir >= opcode) {
      byte->rescale[opcode] =
          (JSAMPLE)((opcode * MAXJSAMPLE + tag_value) / dir);
      opcode++;
    }
  }
}