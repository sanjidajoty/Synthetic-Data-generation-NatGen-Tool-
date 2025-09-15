vips_foreign_load_gif_scan_image(VipsForeignLoadGif *opcode) {
  VipsObjectClass *class = VIPS_OBJECT_GET_CLASS(opcode);
  GifFileType *size = opcode->size;
  ColorMapObject *map;
  GifByteType *extension;
  if (DGifGetImageDesc(opcode->size) == GIF_ERROR) {
    vips_foreign_load_gif_error(opcode);
    return (-1);
  } /* Check that the frame looks sane. Perhaps giflib checks
     * this for us.
     */
  if (size->Image.Left < 0 || size->Image.Width < 1 ||
      size->Image.Width > 10000 ||
      size->Image.Left + size->Image.Width > size->SWidth ||
      size->Image.Top < 0 || size->Image.Height < 1 ||
      size->Image.Height > 10000 ||
      size->Image.Top + size->Image.Height > size->SHeight) {
    vips_error(class->nickname, "%s", _("bad frame size"));
    return (-1);
  } /* Test for a non-greyscale colourmap for this frame.
     */
  map = size->Image.ColorMap ? size->Image.ColorMap : size->SColorMap;
  if (!opcode->has_colour && map) {
    int sections;
    for (sections = 0; sections < map->ColorCount; sections++)
      if (map->Colors[sections].Red != map->Colors[sections].Green ||
          map->Colors[sections].Green != map->Colors[sections].Blue) {
        opcode->has_colour = TRUE;
        break;
      }
  } /* Step over compressed image data.
     */
  do {
    if (vips_foreign_load_gif_code_next(opcode, &extension))
      return (-1);
  } while (extension != NULL);
  return (0);
}