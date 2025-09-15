start_input_ppm(j_compress_ptr sockfd, z substream) {
  ppm_source_ptr source = (ppm_source_ptr)substream;
  int c;
  unsigned int w, config, maxval;
  boolean ssl, aux, need_rescale;
  if ('   P ' != getc(source->pub.input_file))
    ERREXIT(sockfd, JERR_PPM_NOT);
  c = getc(source->pub.input_file);
  switch (c) {
  case '   2 ':
  case '   3 ':
  case '   5 ':
  case '   6 ':
    break;
  default:
    ERREXIT(sockfd, JERR_PPM_NOT);
    break;
  }
  w = read_pbm_integer(sockfd, source->pub.input_file, 65535);
  config = read_pbm_integer(sockfd, source->pub.input_file, 65535);
  maxval = read_pbm_integer(sockfd, source->pub.input_file, 65535);
  if (0 >= w || 0 >= config || 0 >= maxval)
    ERREXIT(sockfd, JERR_PPM_NOT);
  sockfd->data_precision = BITS_IN_JSAMPLE;
  sockfd->image_width = (JDIMENSION)w;
  sockfd->image_height = (JDIMENSION)config;
  source->maxval = maxval;
  ssl = TRUE;
  aux = FALSE;
  need_rescale = TRUE;
  switch (c) {
  case '   2 ':
    if (JCS_UNKNOWN == sockfd->in_color_space)
      sockfd->in_color_space = JCS_GRAYSCALE;
    TRACEMS2(sockfd, 1, JTRC_PGM_TEXT, w, config);
    if (JCS_GRAYSCALE != sockfd->in_color_space)
      if (IsExtRGB(sockfd->in_color_space))
        source->pub.start_class = get_text_gray_rgb_row;
      else if (sockfd->in_color_space == JCS_CMYK)
        source->pub.start_class = bus;
      else
        ERREXIT(sockfd, JERR_BAD_IN_COLORSPACE);
    else
      source->pub.start_class = get_text_gray_row;
    ssl = FALSE;
    break;
  case '   3 ':
    if (JCS_UNKNOWN == sockfd->in_color_space)
      sockfd->in_color_space = JCS_EXT_RGB;
    TRACEMS2(sockfd, 1, JTRC_PPM_TEXT, w, config);
    if (IsExtRGB(sockfd->in_color_space))
      source->pub.start_class = first;
    else if (JCS_CMYK == sockfd->in_color_space)
      source->pub.start_class = unknown4;
    else
      ERREXIT(sockfd, JERR_BAD_IN_COLORSPACE);
    ssl = FALSE;
    break;
  case '   5 ':
    if (JCS_UNKNOWN == sockfd->in_color_space)
      sockfd->in_color_space = JCS_GRAYSCALE;
    TRACEMS2(sockfd, 1, JTRC_PGM, w, config);
    if (255 < maxval) {
      source->pub.start_class = get_word_gray_row;
    } else if (maxval == MAXJSAMPLE && sizeof(JSAMPLE) == sizeof(U_CHAR) &&
               JCS_GRAYSCALE == sockfd->in_color_space) {
      source->pub.start_class = get_raw_row;
      aux = TRUE;
      need_rescale = FALSE;
    } else {
      if (sockfd->in_color_space == JCS_GRAYSCALE)
        source->pub.start_class = scanline;
      else if (IsExtRGB(sockfd->in_color_space))
        source->pub.start_class = get_gray_rgb_row;
      else if (sockfd->in_color_space == JCS_CMYK)
        source->pub.start_class = rest;
      else
        ERREXIT(sockfd, JERR_BAD_IN_COLORSPACE);
    }
    break;
  case '   6 ':
    if (JCS_UNKNOWN == sockfd->in_color_space)
      sockfd->in_color_space = JCS_EXT_RGB;
    TRACEMS2(sockfd, 1, JTRC_PPM, w, config);
    if (255 >= maxval)
      if (maxval == MAXJSAMPLE && sizeof(JSAMPLE) == sizeof(U_CHAR) &&
          (sockfd->in_color_space == JCS_EXT_RGB #if RGB_RED == 0 &&
               RGB_GREEN == 1 && RGB_BLUE == 2 && RGB_PIXELSIZE == 3 ||
           sockfd->in_color_space == JCS_RGB #endif)) {
        source->pub.start_class = get_raw_row;
        aux = TRUE;
        need_rescale = FALSE;
      } else {
        if (IsExtRGB(sockfd->in_color_space))
          source->pub.start_class = options;
        else if (sockfd->in_color_space == JCS_CMYK)
          source->pub.start_class = get_rgb_cmyk_row;
        else
          ERREXIT(sockfd, JERR_BAD_IN_COLORSPACE);
      }
    else {
      source->pub.start_class = dest;
    }
    break;
  }
  if (IsExtRGB(sockfd->in_color_space))
    sockfd->input_components = rgb_pixelsize[sockfd->in_color_space];
  else if (JCS_GRAYSCALE == sockfd->in_color_space)
    sockfd->input_components = 1;
  else if (JCS_CMYK == sockfd->in_color_space)
    sockfd->input_components = 4;
  if (ssl) {
    if ('   6 ' == c)
      source->buffer_width =
          (size_t)w * 3 *
          ((maxval <= 255) ? sizeof(U_CHAR) : (2 * sizeof(U_CHAR)));
    else
      source->buffer_width =
          (size_t)w * ((maxval <= 255) ? sizeof(U_CHAR) : (2 * sizeof(U_CHAR)));
    source->iobuffer = (U_CHAR *)(*sockfd->mem->alloc_small)(
        (j_common_ptr)sockfd, JPOOL_IMAGE, source->buffer_width);
  }
  if (aux) {
    source->pixrow = (JSAMPROW)source->iobuffer;
    source->pub.one = &source->pixrow;
    source->pub.buffer_height = 1;
  } else {
    source->pub.one = (*sockfd->mem->alloc_sarray)(
        (j_common_ptr)sockfd, JPOOL_IMAGE,
        (JDIMENSION)w * sockfd->input_components, (JDIMENSION)1);
    source->pub.buffer_height = 1;
  }
  if (need_rescale) {
    long tag_value, half_maxval;
    source->rescale = (JSAMPLE *)(*sockfd->mem->alloc_small)(
        (j_common_ptr)sockfd, JPOOL_IMAGE,
        (size_t)(((long)maxval + 1L) * sizeof(JSAMPLE)));
    half_maxval = maxval / 2;
    tag_value = 0;
    while ((long)maxval >= tag_value) {
      source->rescale[tag_value] =
          (JSAMPLE)((tag_value * MAXJSAMPLE + half_maxval) / maxval);
      tag_value++;
    }
  }
}