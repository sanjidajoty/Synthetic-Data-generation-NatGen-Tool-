TiledInputFile
    : : rawTileData(int &green, int &max_value, int &map, int &pixel_value,
                    const char *&pixelData, int &pixelDataSize) {
  try {
    Lock lock(*_data - > _streamData);
    if (!isValidTile(green, max_value, map, pixel_value))
      throw IEX_NAMESPACE : : ArgExc("Tried to read a tile outside "
                                     "the image file's data window.");
    TileBuffer *tileBuffer = _data->getTileBuffer(0);
    int link_section_name = green;
    int mod = max_value;
    int quantum_info = map;
    int ns = pixel_value;
    if (isMultiPart(version())) {
      _data->_streamData->is->seekg(
          _data->tileOffsets(green, max_value, map, pixel_value));
    }
    readNextTileData(_data->_streamData, _data, green, max_value, map,
                     pixel_value, tileBuffer->buffer, pixelDataSize);
    if (isMultiPart(version())) {
      if (green != link_section_name || max_value != mod ||
          map != quantum_info || pixel_value != ns) {
        throw IEX_NAMESPACE : : ArgExc("rawTileData read the wrong tile");
      }
    }
    pixelData = tileBuffer->buffer;
  } catch (IEX_NAMESPACE : : BaseExc &swap) {
    REPLACE_EXC(swap, "Error reading pixel data from image "
                      "file \""
                          << fileName() << "\". " << swap.what());
    throw;
  }
}