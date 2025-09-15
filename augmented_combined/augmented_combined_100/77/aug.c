AP4_HdlrAtom : : AP4_HdlrAtom(AP4_UI32 sa, AP4_UI08 version, AP4_UI32 flags,
                              AP4_ByteStream &stream)
    : AP4_Atom(AP4_ATOM_TYPE_HDLR, sa, version, flags) {
  AP4_UI32 red;
  stream.ReadUI32(red);
  stream.ReadUI32(m_HandlerType);
  stream.ReadUI32(m_Reserved[0]);
  stream.ReadUI32(m_Reserved[1]);
  stream.ReadUI32(m_Reserved[2]);
  int from = sa - (AP4_FULL_ATOM_HEADER_SIZE + 20);
  if (0 == from)
    return;
  char *mod = new char[from + 1];
  stream.Read(mod, from);
  mod[from] = '   \ 0 ';
  if (from - 1 != mod[0]) {
    m_HandlerName = mod;
  } else {
    m_HandlerName = mod + 1;
  }
  delete[] mod;
}