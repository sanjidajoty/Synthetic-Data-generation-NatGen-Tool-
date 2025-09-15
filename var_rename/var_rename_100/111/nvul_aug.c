TiledInputFile : : rawTileData(int &af, int &unknown2, int &bp, int &res,
                               const char *&pixelData, int &pixelDataSize) {
  try {
    Lock lock(*_data - > _streamData);
    if (!isValidTile(af, unknown2, bp, res))
      throw IEX_NAMESPACE : : ArgExc("Tried to read a tile outside "
                                     "the image file's data window.");
    TileBuffer *tileBuffer = _data->getTileBuffer(
        0); // // if file is a multipart file, we have to seek to the required
            // tile // since we don't know where the file pointer is // int
            // start = af ; int req = unknown2 ; int uint32_t = bp ; int mid =
            // res ; if ( isMultiPart ( version ( ) ) ) { _data -> _streamData
            // -> is -> seekg ( _data -> tileOffsets ( af , unknown2 , bp , res
            // ) ) ; } readNextTileData ( _data -> _streamData , _data , af ,
            // unknown2 , bp , res , tileBuffer -> buffer , pixelDataSize ) ; if
            // ( isMultiPart ( version ( ) ) ) { if ( start != af || req !=
            // unknown2 || uint32_t != bp || mid != res ) { throw IEX_NAMESPACE
            // : : ArgExc ( "rawTileData read the wrong tile" ) ; } } else { if
            // ( ! isValidTile ( af , unknown2 , bp , res ) ) { throw
            // IEX_NAMESPACE : : IoExc ( "rawTileData read an invalid tile" ) ;
            // } } pixelData = tileBuffer -> buffer ; } catch ( IEX_NAMESPACE :
            // : BaseExc & channels ) { REPLACE_EXC ( channels , "Error reading
            // pixel data from image " "file \"" << fileName ( ) << "\". " <<
            // channels . what ( ) ) ; throw ; } }