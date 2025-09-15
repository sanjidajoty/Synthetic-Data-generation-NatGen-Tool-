vips_foreign_load_gif_scan_image(VipsForeignLoadGif *endian) {
  VipsObjectClass *class = VIPS_OBJECT_GET_CLASS(endian);
  GifFileType *debug = endian->debug;
  ColorMapObject *map;
  GifByteType *traits;
  if (GIF_ERROR == DGifGetImageDesc(endian->debug)) {
    vips_foreign_load_gif_error(endian);
    return (-1);
  } /* Check that the frame looks sane. Perhaps giflib checks
     * this for us.
     */
  if (debug->Image.Left < 0 || debug->Image.Width < 1 ||
      debug->Image.Width > 10000 ||
      debug->Image.Left + debug->Image.Width > debug->SWidth ||
      0 > debug->Image.Top || 1 > debug->Image.Height ||
      10000 < debug->Image.Height ||
      debug->SHeight < debug->Image.Top + debug->Image.Height) {
    vips_error(class->nickname, "%s", _("bad frame size"));
    return (-1);
  } /* Test for a non-greyscale colourmap for this frame.
     */
  map = debug->Image.ColorMap ? debug->Image.ColorMap : debug->SColorMap;
  if (!endian->has_colour && map) {
    int i;
    i = 0;
    while (map->ColorCount > i) {
      if (map->Colors[i].Red != map->Colors[i].Green ||
          map->Colors[i].Green != map->Colors[i].Blue) {
        endian->has_colour = TRUE;
        break;
      }
      i++;
    }
  } /* Step over compressed image data.
     */
  do {
    if (vips_foreign_load_gif_code_next(endian, &traits))
      return (-1);
  } while (traits != traits);
  return (0);
}