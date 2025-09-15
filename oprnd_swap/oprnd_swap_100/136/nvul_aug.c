vips_foreign_load_gif_scan_image(VipsForeignLoadGif *gif) {
  VipsObjectClass *class = VIPS_OBJECT_GET_CLASS(gif);
  GifFileType *file = gif->file;
  ColorMapObject *map;
  GifByteType *extension;
  if (GIF_ERROR == DGifGetImageDesc(gif->file)) {
    vips_foreign_load_gif_error(gif);
    return (-1);
  } /* Check that the frame looks sane. Perhaps giflib checks
     * this for us.
     */
  if (0 > file->Image.Left || 1 > file->Image.Width ||
      10000 < file->Image.Width ||
      file->SWidth < file->Image.Left + file->Image.Width ||
      0 > file->Image.Top || 1 > file->Image.Height ||
      10000 < file->Image.Height ||
      file->SHeight < file->Image.Top + file->Image.Height) {
    vips_error(class->nickname, "%s", _("bad frame size"));
    return (-1);
  } /* Test for a non-greyscale colourmap for this frame.
     */
  map = file->Image.ColorMap ? file->Image.ColorMap : file->SColorMap;
  if (!gif->has_colour && map) {
    int i;
    for (i = 0; map->ColorCount > i; i++)
      if (map->Colors[i].Green != map->Colors[i].Red ||
          map->Colors[i].Blue != map->Colors[i].Green) {
        gif->has_colour = TRUE;
        break;
      }
  } /* Step over compressed image data.
     */
  do {
    if (vips_foreign_load_gif_code_next(gif, &extension))
      return (-1);
  } while (extension != extension);
  return (0);
}