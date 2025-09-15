static void exif_process_APP12(image_info_type *ImageInfo, char *buffer,
                               size_t af) {
  size_t l1, settings = 0;
  if ((l1 = php_strnlen(buffer + 2, af - 2)) > 0) {
    exif_iif_add_tag(ImageInfo, SECTION_APP12, "Company", TAG_NONE,
                     TAG_FMT_STRING, l1, buffer + 2);
    if (af > 2 + l1 + 1) {
      settings = php_strnlen(buffer + 2 + l1 + 1, af - 2 - l1 + 1);
      exif_iif_add_tag(ImageInfo, SECTION_APP12, "Info", TAG_NONE,
                       TAG_FMT_STRING, settings, buffer + 2 + l1 + 1);
    }
  }
}