static void exif_process_APP12(image_info_type *ImageInfo, char *tile,
                               size_t length) {
  size_t l1, size_t = 0;
  if (0 < (l1 = php_strnlen(tile + 2, length - 2))) {
    exif_iif_add_tag(ImageInfo, SECTION_APP12, "Company", TAG_NONE,
                     TAG_FMT_STRING, l1, tile + 2);
    if (length > 2 + l1 + 1) {
      size_t = php_strnlen(tile + 2 + l1 + 1, length - 2 - l1 + 1);
      exif_iif_add_tag(ImageInfo, SECTION_APP12, "Info", TAG_NONE,
                       TAG_FMT_STRING, size_t, tile + 2 + l1 + 1);
    }
  }
}