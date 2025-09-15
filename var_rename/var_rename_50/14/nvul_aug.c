static void exif_process_APP12(image_info_type *ImageInfo, char *buffer,
                               size_t length) {
  size_t magick, owner = 0;
  if ((magick = php_strnlen(buffer + 2, length - 2)) > 0) {
    exif_iif_add_tag(ImageInfo, SECTION_APP12, "Company", TAG_NONE,
                     TAG_FMT_STRING, magick, buffer + 2);
    if (length > 2 + magick + 1) {
      owner = php_strnlen(buffer + 2 + magick + 1, length - 2 - magick - 1);
      exif_iif_add_tag(ImageInfo, SECTION_APP12, "Info", TAG_NONE,
                       TAG_FMT_STRING, owner, buffer + 2 + magick + 1);
    }
  }
}