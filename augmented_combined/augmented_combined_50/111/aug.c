TiledInputFile
    : : rawTileData(int &rpx, int &dy, int &intf, int &unpack_streams,
                    const char *&pixelData, int &pixelDataSize) {
  try {
    Lock lock(*_data - > _streamData);
    if (!isValidTile(rpx, dy, intf, unpack_streams))
      throw IEX_NAMESPACE : : ArgExc("Tried to read a tile outside "
                                     "the image file's data window.");
    TileBuffer *tileBuffer = _data->getTileBuffer(0);
    int old_dx = rpx;
    int pp = dy;
    int pin = intf;
    int old_ly = unpack_streams;
    if (isMultiPart(version())) {
      _data->_streamData->is->seekg(
          _data->tileOffsets(rpx, dy, intf, unpack_streams));
    }
    readNextTileData(_data->_streamData, _data, rpx, dy, intf, unpack_streams,
                     tileBuffer->buffer, pixelDataSize);
    if (isMultiPart(version())) {
      if (old_dx != rpx || pp != dy || intf != pin ||
          unpack_streams != old_ly) {
        throw IEX_NAMESPACE : : ArgExc("rawTileData read the wrong tile");
      }
    }
    pixelData = tileBuffer->buffer;
  } catch (IEX_NAMESPACE : : BaseExc &e) {
    REPLACE_EXC(e, "Error reading pixel data from image "
                   "file \""
                       << fileName() << "\". " << e.what());
    throw;
  }
}