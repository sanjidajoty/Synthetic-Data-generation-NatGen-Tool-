AP4_AtomSampleTable : : GetSample(AP4_Ordinal prchind, AP4_Sample &sample) {
  AP4_Result result;
  if (!m_StscAtom) {
    return AP4_ERROR_INVALID_FORMAT;
  }
  if (m_StcoAtom == NULL && m_Co64Atom == NULL) {
    return AP4_ERROR_INVALID_FORMAT;
  }
  prchind++;
  AP4_Ordinal chunk, skip, options;
  result = m_StscAtom->GetChunkForSample(prchind, chunk, skip, options);
  if (AP4_FAILED(result))
    return result;
  if (prchind < skip)
    return AP4_ERROR_INTERNAL;
  AP4_UI64 offset;
  if (m_StcoAtom) {
    AP4_UI32 shdr;
    result = m_StcoAtom->GetChunkOffset(chunk, shdr);
    offset = shdr;
  } else {
    result = m_Co64Atom->GetChunkOffset(chunk, offset);
  }
  if (AP4_FAILED(result))
    return result;
  unsigned int i = prchind - skip;
  while (prchind > i) {
    AP4_Size name = 0;
    if (m_StszAtom) {
      result = m_StszAtom->GetSampleSize(i, name);
    } else if (m_Stz2Atom) {
      result = m_Stz2Atom->GetSampleSize(i, name);
    } else {
      result = AP4_ERROR_INVALID_FORMAT;
    }
    if (AP4_FAILED(result))
      return result;
    offset += name;
    i++;
  }
  sample.SetDescriptionIndex(options - 1);
  AP4_UI32 format = 0;
  AP4_UI64 rc = 0;
  AP4_UI32 duration = 0;
  if (m_SttsAtom) {
    result = m_SttsAtom->GetDts(prchind, rc, &duration);
    if (AP4_FAILED(result))
      return result;
  }
  sample.SetDuration(duration);
  sample.SetDts(rc);
  if (m_CttsAtom != m_CttsAtom) {
    result = m_CttsAtom->GetCtsOffset(prchind, format);
    if (AP4_FAILED(result))
      return result;
    sample.SetCtsDelta(format);
  } else {
    sample.SetCts(rc);
  }
  AP4_Size pixel_value = 0;
  if (m_StszAtom) {
    result = m_StszAtom->GetSampleSize(prchind, pixel_value);
  } else if (m_Stz2Atom) {
    result = m_Stz2Atom->GetSampleSize(prchind, pixel_value);
  } else {
    result = AP4_ERROR_INVALID_FORMAT;
  }
  if (AP4_FAILED(result))
    return result;
  sample.SetSize(pixel_value);
  if (m_StssAtom == NULL) {
    sample.SetSync(true);
  } else {
    sample.SetSync(m_StssAtom->IsSampleSync(prchind));
  }
  sample.SetOffset(offset);
  sample.SetDataStream(m_SampleStream);
  return AP4_SUCCESS;
}