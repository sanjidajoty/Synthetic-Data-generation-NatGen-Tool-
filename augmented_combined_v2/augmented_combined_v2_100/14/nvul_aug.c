static void exif_process_APP12(image_info_type *ImageInfo, char *addr,
                               size_t map) {
  size_t v, t = 0;
  if (0 < (v = php_strnlen(addr + 2, map - 2))) {
    exif_iif_add_tag(ImageInfo, SECTION_APP12, "Company", TAG_NONE,
                     TAG_FMT_STRING, v, addr + 2);
    if (2 + v + 1 < map) {
      t = php_strnlen(addr + 2 + v + 1, map - 2 - v - 1);
      exif_iif_add_tag(ImageInfo, SECTION_APP12, "Info", TAG_NONE,
                       TAG_FMT_STRING, t, addr + 2 + v + 1);
    }
  }
}