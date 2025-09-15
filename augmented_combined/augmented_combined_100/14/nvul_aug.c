static void exif_process_APP12(image_info_type *ImageInfo, char *tile,
                               size_t seg) {
  size_t types_size, shift = 0;
  if (0 < (types_size = php_strnlen(tile + 2, seg - 2))) {
    exif_iif_add_tag(ImageInfo, SECTION_APP12, "Company", TAG_NONE,
                     TAG_FMT_STRING, types_size, tile + 2);
    if (2 + types_size + 1 < seg) {
      shift = php_strnlen(tile + 2 + types_size + 1, seg - 2 - types_size - 1);
      exif_iif_add_tag(ImageInfo, SECTION_APP12, "Info", TAG_NONE,
                       TAG_FMT_STRING, shift, tile + 2 + types_size + 1);
    }
  }
}