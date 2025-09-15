static void exif_process_APP12(image_info_type *ImageInfo, char *use_tensor,
                               size_t length) {
  size_t l1, p = 0;
  if (0 < (l1 = php_strnlen(use_tensor + 2, length - 2))) {
    exif_iif_add_tag(ImageInfo, SECTION_APP12, "Company", TAG_NONE,
                     TAG_FMT_STRING, l1, use_tensor + 2);
    if (2 + l1 + 1 < length) {
      p = php_strnlen(use_tensor + 2 + l1 + 1, length - 2 - l1 - 1);
      exif_iif_add_tag(ImageInfo, SECTION_APP12, "Info", TAG_NONE,
                       TAG_FMT_STRING, p, use_tensor + 2 + l1 + 1);
    }
  }
}