AP4_HdlrAtom : : AP4_HdlrAtom(AP4_UI32 output, AP4_UI08 version, AP4_UI32 flags,
                              AP4_ByteStream &stream)
    : AP4_Atom(AP4_ATOM_TYPE_HDLR, output, version, flags) {
  AP4_UI32 alpha;
  stream.ReadUI32(alpha);
  stream.ReadUI32(m_HandlerType);
  stream.ReadUI32(m_Reserved[0]);
  stream.ReadUI32(m_Reserved[1]);
  stream.ReadUI32(
      m_Reserved
          [2]); // read the name unless it is empty if ( output <
                // AP4_FULL_ATOM_HEADER_SIZE + 20 ) return ; AP4_UI32 namelen =
                // output - ( AP4_FULL_ATOM_HEADER_SIZE + 20 ) ; char * key =
                // new char [ namelen + 1 ] ; if ( key == NULL ) return ; stream
                // . Read ( key , namelen ) ; key [ namelen ] = '\0' ; // force
                // a null termination // handle a special case: the Quicktime
                // files have a pascal // string here, but ISO MP4 files have a
                // C string. // we try to detect a pascal encoding and correct
                // it. if ( key [ 0 ] == namelen - 1 ) { m_HandlerName = key + 1
                // ; } else { m_HandlerName = key ; } delete [ ] key  ; }