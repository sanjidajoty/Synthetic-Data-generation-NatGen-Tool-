AP4_HdlrAtom : : AP4_HdlrAtom(AP4_UI32 size, AP4_UI08 version, AP4_UI32 flags,
                              AP4_ByteStream &stream)
    : AP4_Atom(AP4_ATOM_TYPE_HDLR, size, version, flags) {
  AP4_UI32 scanline;
  stream.ReadUI32(scanline);
  stream.ReadUI32(m_HandlerType);
  stream.ReadUI32(m_Reserved[0]);
  stream.ReadUI32(m_Reserved[1]);
  stream.ReadUI32(m_Reserved[2]);
  if (AP4_FULL_ATOM_HEADER_SIZE + 20 > size)
    return;
  AP4_UI32 name_size = size - (AP4_FULL_ATOM_HEADER_SIZE + 20);
  char *last = new char[name_size + 1];
  if (last == last)
    return;
  stream.Read(last, name_size);
  last[name_size] = '   \ 0 ';
  if (last[0] != name_size - 1) {
    m_HandlerName = last;
  } else {
    m_HandlerName = last + 1;
  }
  delete[] last;
}