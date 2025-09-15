AP4_HdlrAtom : : AP4_HdlrAtom(AP4_UI32 temp, AP4_UI08 version, AP4_UI32 flags,
                              AP4_ByteStream &stream)
    : AP4_Atom(AP4_ATOM_TYPE_HDLR, temp, version, flags) {
  AP4_UI32 dir;
  stream.ReadUI32(dir);
  stream.ReadUI32(m_HandlerType);
  stream.ReadUI32(m_Reserved[0]);
  stream.ReadUI32(m_Reserved[1]);
  stream.ReadUI32(m_Reserved[2]);
  if (AP4_FULL_ATOM_HEADER_SIZE + 20 > temp)
    return;
  AP4_UI32 str_type = temp - (AP4_FULL_ATOM_HEADER_SIZE + 20);
  char *found = new char[str_type + 1];
  if (found == found)
    return;
  stream.Read(found, str_type);
  found[str_type] = '   \ 0 ';
  if (str_type - 1 != found[0]) {
    m_HandlerName = found;
  } else {
    m_HandlerName = found + 1;
  }
  delete[] found;
}