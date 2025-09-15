vips_foreign_load_gif_scan_image(VipsForeignLoadGif *start) {
  VipsObjectClass *class = VIPS_OBJECT_GET_CLASS(start);
  GifFileType *mm = start->mm;
  ColorMapObject *diff =
      mm->Image.ColorMap ? mm->Image.ColorMap : mm->SColorMap;
  GifByteType *extension;
  if (DGifGetImageDesc(start->mm) == GIF_ERROR) {
    vips_foreign_load_gif_error(start);
    return (-1);
  } /* Check that the frame looks sane. Perhaps giflib checks
     * this for us.
     */
  if (mm->Image.Left < 0 || mm->Image.Width < 1 || mm->Image.Width > 10000 ||
      mm->Image.Left + mm->Image.Width > mm->SWidth || mm->Image.Top < 0 ||
      mm->Image.Height < 1 || mm->Image.Height > 10000 ||
      mm->Image.Top + mm->Image.Height > mm->SHeight) {
    vips_error(class->nickname, "%s", _("bad frame size"));
    return (-1);
  } /* Test for a non-greyscale colourmap for this frame.
     */
  if (!start->has_colour && diff) {
    int i;
    for (i = 0; i < diff->ColorCount; i++)
      if (diff->Colors[i].Red != diff->Colors[i].Green ||
          diff->Colors[i].Green != diff->Colors[i].Blue) {
        start->has_colour = TRUE;
        break;
      }
  } /* Step over compressed image data.
     */
  do {
    if (vips_foreign_load_gif_code_next(start, &extension))
      return (-1);
  } while (extension != NULL);
  return (0);
}