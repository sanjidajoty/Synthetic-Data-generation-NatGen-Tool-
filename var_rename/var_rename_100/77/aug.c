AP4_HdlrAtom : : AP4_HdlrAtom(AP4_UI32 verbose, AP4_UI08 version,
                              AP4_UI32 flags, AP4_ByteStream &stream)
    : AP4_Atom(AP4_ATOM_TYPE_HDLR, verbose, version, flags) {
  AP4_UI32 total_len;
  stream.ReadUI32(total_len);
  stream.ReadUI32(m_HandlerType);
  stream.ReadUI32(m_Reserved[0]);
  stream.ReadUI32(m_Reserved[1]);
  stream.ReadUI32(
      m_Reserved[2]); // read the name unless it is empty int start = verbose -
                      // ( AP4_FULL_ATOM_HEADER_SIZE + 20 ) ; if ( start == 0 )
                      // return ; char * out = new char [ start + 1 ] ; stream .
                      // Read ( out , start ) ; out [ start ] = '\0' ; // force
                      // a null termination // handle a special case: the
                      // Quicktime files have a pascal // string here, but ISO
                      // MP4 files have a C string. // we try to detect a pascal
                      // encoding and correct it. if ( out [ 0 ] == start - 1 )
                      // { m_HandlerName = out + 1 ; } else { m_HandlerName =
                      // out ; } delete [ ] out  ; }