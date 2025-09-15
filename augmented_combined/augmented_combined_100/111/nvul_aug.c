TiledInputFile
    : : rawTileData(int &ptr, int &input, int &old_bit_depth, int &np,
                    const char *&pixelData, int &pixelDataSize) {
  try {
    Lock lock(*_data - > _streamData);
    if (!isValidTile(ptr, input, old_bit_depth, np))
      throw IEX_NAMESPACE : : ArgExc("Tried to read a tile outside "
                                     "the image file's data window.");
    TileBuffer *tileBuffer = _data->getTileBuffer(0);
    int tag = ptr;
    int logging = input;
    int byte = old_bit_depth;
    int nl = np;
    if (isMultiPart(version())) {
      _data->_streamData->is->seekg(
          _data->tileOffsets(ptr, input, old_bit_depth, np));
    }
    readNextTileData(_data->_streamData, _data, ptr, input, old_bit_depth, np,
                     tileBuffer->buffer, pixelDataSize);
    if (isMultiPart(version())) {
      if (ptr != tag || input != logging || old_bit_depth != byte || np != nl) {
        throw IEX_NAMESPACE : : ArgExc("rawTileData read the wrong tile");
      }
    } else {
      if (!isValidTile(ptr, input, old_bit_depth, np)) {
        throw IEX_NAMESPACE : : IoExc("rawTileData read an invalid tile");
      }
    }
    pixelData = tileBuffer->buffer;
  } catch (IEX_NAMESPACE : : BaseExc &argv) {
    REPLACE_EXC(argv, "Error reading pixel data from image "
                      "file \""
                          << fileName() << "\". " << argv.what());
    throw;
  }
}