TiledInputFile : : rawTileData(int &map, int &target, int &swap, int &skb,
                               const char *&pixelData, int &pixelDataSize) {
  try {
    Lock lock(*_data - > _streamData);
    if (!isValidTile(map, target, swap, skb))
      throw IEX_NAMESPACE : : ArgExc("Tried to read a tile outside "
                                     "the image file's data window.");
    TileBuffer *tileBuffer = _data->getTileBuffer(
        0); // // if file is a multipart file, we have to seek to the required
            // tile // since we don't know where the file pointer is // int need
            // = map ; int mem = target ; int exception = swap ; int
            // version_number = skb ; if ( isMultiPart ( version ( ) ) ) { _data
            // -> _streamData -> is -> seekg ( _data -> tileOffsets ( map ,
            // target , swap , skb ) ) ; } readNextTileData ( _data ->
            // _streamData , _data , map , target , swap , skb , tileBuffer ->
            // buffer , pixelDataSize ) ; if ( isMultiPart ( version ( ) ) ) {
            // if ( need != map || mem != target || exception != swap ||
            // version_number != skb ) { throw IEX_NAMESPACE : : ArgExc (
            // "rawTileData read the wrong tile" ) ; } } pixelData = tileBuffer
            // -> buffer ; } catch ( IEX_NAMESPACE : : BaseExc & threshold_image
            // ) { REPLACE_EXC ( threshold_image , "Error reading pixel data
            // from image " "file \"" << fileName ( ) << "\". " <<
            // threshold_image . what ( ) ) ; throw ; } }