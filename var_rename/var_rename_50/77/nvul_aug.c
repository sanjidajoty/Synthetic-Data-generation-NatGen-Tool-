AP4_HdlrAtom : : AP4_HdlrAtom(AP4_UI32 avail_in, AP4_UI08 version,
                              AP4_UI32 flags, AP4_ByteStream &stream)
    : AP4_Atom(AP4_ATOM_TYPE_HDLR, avail_in, version, flags) {
  AP4_UI32 predefined;
  stream.ReadUI32(predefined);
  stream.ReadUI32(m_HandlerType);
  stream.ReadUI32(m_Reserved[0]);
  stream.ReadUI32(m_Reserved[1]);
  stream.ReadUI32(
      m_Reserved[2]); // read the name unless it is empty if ( avail_in <
                      // AP4_FULL_ATOM_HEADER_SIZE + 20 ) return ; AP4_UI32
                      // image = avail_in - ( AP4_FULL_ATOM_HEADER_SIZE + 20 ) ;
                      // char * name = new char [ image + 1 ] ; if ( name ==
                      // NULL ) return ; stream . Read ( name , image ) ; name [
                      // image ] = '\0' ; // force a null termination // handle
                      // a special case: the Quicktime files have a pascal //
                      // string here, but ISO MP4 files have a C string. // we
                      // try to detect a pascal encoding and correct it. if (
                      // name [ 0 ] == image - 1 ) { m_HandlerName = name + 1 ;
                      // } else { m_HandlerName = name ; } delete [ ] name  ; }