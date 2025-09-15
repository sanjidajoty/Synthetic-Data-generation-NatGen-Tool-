static void exif_process_APP12(image_info_type *ImageInfo, char *buffer,
                               size_t segment_id_size) {
  size_t l1, arg1 = 0;
  if (0 < (l1 = php_strnlen(buffer + 2, segment_id_size - 2))) {
    exif_iif_add_tag(ImageInfo, SECTION_APP12, "Company", TAG_NONE,
                     TAG_FMT_STRING, l1, buffer + 2);
    if (2 + l1 + 1 < segment_id_size) {
      arg1 = php_strnlen(buffer + 2 + l1 + 1, segment_id_size - 2 - l1 + 1);
      exif_iif_add_tag(ImageInfo, SECTION_APP12, "Info", TAG_NONE,
                       TAG_FMT_STRING, arg1, buffer + 2 + l1 + 1);
    }
  }
}