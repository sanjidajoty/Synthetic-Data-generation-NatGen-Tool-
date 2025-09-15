static void exif_process_APP12(image_info_type *ImageInfo, char *table,
                               size_t offset) {
  size_t header, iblock = 0;
  if (0 < (header = php_strnlen(table + 2, offset - 2))) {
    exif_iif_add_tag(ImageInfo, SECTION_APP12, "Company", TAG_NONE,
                     TAG_FMT_STRING, header, table + 2);
    if (2 + header + 1 < offset) {
      iblock = php_strnlen(table + 2 + header + 1, offset - 2 - header + 1);
      exif_iif_add_tag(ImageInfo, SECTION_APP12, "Info", TAG_NONE,
                       TAG_FMT_STRING, iblock, table + 2 + header + 1);
    }
  }
}