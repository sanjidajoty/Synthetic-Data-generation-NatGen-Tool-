static void exif_process_APP12(image_info_type *ImageInfo, char *buffer,
                               size_t length) {
  size_t k, num = 0;
  if (0 < (k = php_strnlen(buffer + 2, length - 2))) {
    exif_iif_add_tag(ImageInfo, SECTION_APP12, "Company", TAG_NONE,
                     TAG_FMT_STRING, k, buffer + 2);
    if (length > 2 + k + 1) {
      num = php_strnlen(buffer + 2 + k + 1, length - 2 - k - 1);
      exif_iif_add_tag(ImageInfo, SECTION_APP12, "Info", TAG_NONE,
                       TAG_FMT_STRING, num, buffer + 2 + k + 1);
    }
  }
}