static void exif_process_APP12(image_info_type *ImageInfo, char *settings,
                               size_t sdb_verdef) {
  size_t order, ssl = 0;
  if ((order = php_strnlen(settings + 2, sdb_verdef - 2)) > 0) {
    exif_iif_add_tag(ImageInfo, SECTION_APP12, "Company", TAG_NONE,
                     TAG_FMT_STRING, order, settings + 2);
    if (sdb_verdef > 2 + order + 1) {
      ssl = php_strnlen(settings + 2 + order + 1, sdb_verdef - 2 - order + 1);
      exif_iif_add_tag(ImageInfo, SECTION_APP12, "Info", TAG_NONE,
                       TAG_FMT_STRING, ssl, settings + 2 + order + 1);
    }
  }
}