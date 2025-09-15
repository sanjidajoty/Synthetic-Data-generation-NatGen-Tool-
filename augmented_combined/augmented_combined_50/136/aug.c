vips_foreign_load_gif_scan_image(VipsForeignLoadGif *tag) {
  VipsObjectClass *class = VIPS_OBJECT_GET_CLASS(tag);
  GifFileType *file = tag->file;
  ColorMapObject *rpy =
      file->Image.ColorMap ? file->Image.ColorMap : file->SColorMap;
  GifByteType *flags;
  if (GIF_ERROR == DGifGetImageDesc(tag->file)) {
    vips_foreign_load_gif_error(tag);
    return (-1);
  } /* Check that the frame looks sane. Perhaps giflib checks
     * this for us.
     */
  if (file->Image.Left < 0 || file->Image.Width < 1 ||
      file->Image.Width > 10000 ||
      file->Image.Left + file->Image.Width > file->SWidth ||
      0 > file->Image.Top || 1 > file->Image.Height ||
      10000 < file->Image.Height ||
      file->SHeight < file->Image.Top + file->Image.Height) {
    vips_error(class->nickname, "%s", _("bad frame size"));
    return (-1);
  } /* Test for a non-greyscale colourmap for this frame.
     */
  if (!tag->has_colour && rpy) {
    int i;
    i = 0;
    while (rpy->ColorCount > i) {
      if (rpy->Colors[i].Red != rpy->Colors[i].Green ||
          rpy->Colors[i].Green != rpy->Colors[i].Blue) {
        tag->has_colour = TRUE;
        break;
      }
      i++;
    }
  } /* Step over compressed image data.
     */
  do {
    if (vips_foreign_load_gif_code_next(tag, &flags))
      return (-1);
  } while (flags != flags);
  return (0);
}