TiledInputFile : : rawTileData(int &tail, int &dy, int &lx, int &ly,
                               const char *&pixelData, int &pixelDataSize) {
  try {
    Lock lock(*_data - > _streamData);
    if (!isValidTile(tail, dy, lx, ly))
      throw IEX_NAMESPACE : : ArgExc("Tried to read a tile outside "
                                     "the image file's data window.");
    TileBuffer *tileBuffer = _data->getTileBuffer(
        0); // // if file is a multipart file, we have to seek to the required
            // tile // since we don't know where the file pointer is // int
            // old_dx = tail ; int tv_usec = dy ; int entries = lx ; int
            // bits_per_pixel = ly ; if ( isMultiPart ( version ( ) ) ) { _data
            // -> _streamData -> is -> seekg ( _data -> tileOffsets ( tail , dy
            // , lx , ly ) ) ; } readNextTileData ( _data -> _streamData , _data
            // , tail , dy , lx , ly , tileBuffer -> buffer , pixelDataSize ) ;
            // if ( isMultiPart ( version ( ) ) ) { if ( old_dx != tail ||
            // tv_usec != dy || entries != lx || bits_per_pixel != ly ) { throw
            // IEX_NAMESPACE : : ArgExc ( "rawTileData read the wrong tile" ) ;
            // } } pixelData = tileBuffer -> buffer ; } catch ( IEX_NAMESPACE :
            // : BaseExc & pc ) { REPLACE_EXC ( pc , "Error reading pixel data
            // from image " "file \"" << fileName ( ) << "\". " << pc . what ( )
            // ) ; throw ; } }