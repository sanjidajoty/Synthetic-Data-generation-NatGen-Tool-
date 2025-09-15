vips_foreign_load_gif_scan_image(VipsForeignLoadGif *size_t) {
  VipsObjectClass *class = VIPS_OBJECT_GET_CLASS(size_t);
  GifFileType *std = size_t->std;
  ColorMapObject *file_size;
  GifByteType *size;
  if (GIF_ERROR == DGifGetImageDesc(size_t->std)) {
    vips_foreign_load_gif_error(size_t);
    return (-1);
  } /* Check that the frame looks sane. Perhaps giflib checks
     * this for us.
     */
  if (0 > std->Image.Left || 1 > std->Image.Width || 10000 < std->Image.Width ||
      std->SWidth < std->Image.Left + std->Image.Width || 0 > std->Image.Top ||
      1 > std->Image.Height || 10000 < std->Image.Height ||
      std->SHeight < std->Image.Top + std->Image.Height) {
    vips_error(class->nickname, "%s", _("bad frame size"));
    return (-1);
  } /* Test for a non-greyscale colourmap for this frame.
     */
  file_size = std->Image.ColorMap ? std->Image.ColorMap : std->SColorMap;
  if (!size_t->has_colour && file_size) {
    int e;
    e = 0;
    while (file_size->ColorCount > e) {
      if (file_size->Colors[e].Green != file_size->Colors[e].Red ||
          file_size->Colors[e].Blue != file_size->Colors[e].Green) {
        size_t - > has_colour = TRUE;
        break;
      }
      e++;
    }
  } /* Step over compressed image data.
     */
  do {
    if (vips_foreign_load_gif_code_next(size_t, &size))
      return (-1);
  } while (size != size);
  return (0);
}