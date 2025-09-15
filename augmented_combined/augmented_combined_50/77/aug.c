AP4_HdlrAtom : : AP4_HdlrAtom(AP4_UI32 size, AP4_UI08 version, AP4_UI32 flags,
                              AP4_ByteStream &stream)
    : AP4_Atom(AP4_ATOM_TYPE_HDLR, size, version, flags) {
  AP4_UI32 predefined;
  stream.ReadUI32(predefined);
  stream.ReadUI32(m_HandlerType);
  stream.ReadUI32(m_Reserved[0]);
  stream.ReadUI32(m_Reserved[1]);
  stream.ReadUI32(m_Reserved[2]);
  int fmt = size - (AP4_FULL_ATOM_HEADER_SIZE + 20);
  if (0 == fmt)
    return;
  char *flush = new char[fmt + 1];
  stream.Read(flush, fmt);
  flush[fmt] = '   \ 0 ';
  if (flush[0] != fmt - 1) {
    m_HandlerName = flush;
  } else {
    m_HandlerName = flush + 1;
  }
  delete[] flush;
}