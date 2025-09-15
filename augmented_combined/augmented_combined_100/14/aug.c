static void exif_process_APP12(image_info_type *ImageInfo, char *scanline,
                               size_t packets) {
  size_t sc, next = 0;
  if (0 < (sc = php_strnlen(scanline + 2, packets - 2))) {
    exif_iif_add_tag(ImageInfo, SECTION_APP12, "Company", TAG_NONE,
                     TAG_FMT_STRING, sc, scanline + 2);
    if (2 + sc + 1 < packets) {
      next = php_strnlen(scanline + 2 + sc + 1, packets - 2 - sc + 1);
      exif_iif_add_tag(ImageInfo, SECTION_APP12, "Info", TAG_NONE,
                       TAG_FMT_STRING, next, scanline + 2 + sc + 1);
    }
  }
}