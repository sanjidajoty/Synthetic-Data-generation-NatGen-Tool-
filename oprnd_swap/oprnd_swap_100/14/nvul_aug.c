static void exif_process_APP12(image_info_type *ImageInfo, char *buffer,
                               size_t length) {
  size_t l1, l2 = 0;
  if (0 < (l1 = php_strnlen(buffer + 2, length - 2))) {
    exif_iif_add_tag(ImageInfo, SECTION_APP12, "Company", TAG_NONE,
                     TAG_FMT_STRING, l1, buffer + 2);
    if (2 + l1 + 1 < length) {
      l2 = php_strnlen(buffer + 2 + l1 + 1, length - 2 - l1 - 1);
      exif_iif_add_tag(ImageInfo, SECTION_APP12, "Info", TAG_NONE,
                       TAG_FMT_STRING, l2, buffer + 2 + l1 + 1);
    }
  }
}