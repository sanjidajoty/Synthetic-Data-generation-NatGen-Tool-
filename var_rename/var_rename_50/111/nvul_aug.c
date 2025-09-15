TiledInputFile : : rawTileData(int &j, int &chunk, int &output_len, int &ly,
                               const char *&pixelData, int &pixelDataSize) {
  try {
    Lock lock(*_data - > _streamData);
    if (!isValidTile(j, chunk, output_len, ly))
      throw IEX_NAMESPACE : : ArgExc("Tried to read a tile outside "
                                     "the image file's data window.");
    TileBuffer *tileBuffer = _data->getTileBuffer(
        0); // // if file is a multipart file, we have to seek to the required
            // tile // since we don't know where the file pointer is // int map
            // = j ; int old_dy = chunk ; int old_lx = output_len ; int old_ly =
            // ly ; if ( isMultiPart ( version ( ) ) ) { _data -> _streamData ->
            // is -> seekg ( _data -> tileOffsets ( j , chunk , output_len , ly
            // ) ) ; } readNextTileData ( _data -> _streamData , _data , j ,
            // chunk , output_len , ly , tileBuffer -> buffer , pixelDataSize )
            // ; if ( isMultiPart ( version ( ) ) ) { if ( map != j || old_dy !=
            // chunk || old_lx != output_len || old_ly != ly ) { throw
            // IEX_NAMESPACE : : ArgExc ( "rawTileData read the wrong tile" ) ;
            // } } else { if ( ! isValidTile ( j , chunk , output_len , ly ) ) {
            // throw IEX_NAMESPACE : : IoExc ( "rawTileData read an invalid
            // tile" ) ; } } pixelData = tileBuffer -> buffer ; } catch (
            // IEX_NAMESPACE : : BaseExc & mrb ) { REPLACE_EXC ( mrb , "Error
            // reading pixel data from image " "file \"" << fileName ( ) << "\".
            // " << mrb . what ( ) ) ; throw ; } }