static void exif_process_APP12(image_info_type *ImageInfo, char *temp,
                               size_t bp) {
  size_t sdb, passwd = 0;
  if ((sdb = php_strnlen(temp + 2, bp - 2)) > 0) {
    exif_iif_add_tag(ImageInfo, SECTION_APP12, "Company", TAG_NONE,
                     TAG_FMT_STRING, sdb, temp + 2);
    if (bp > 2 + sdb + 1) {
      passwd = php_strnlen(temp + 2 + sdb + 1, bp - 2 - sdb - 1);
      exif_iif_add_tag(ImageInfo, SECTION_APP12, "Info", TAG_NONE,
                       TAG_FMT_STRING, passwd, temp + 2 + sdb + 1);
    }
  }
}