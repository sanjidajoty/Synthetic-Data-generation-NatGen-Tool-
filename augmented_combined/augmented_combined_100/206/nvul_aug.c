AP4_AtomSampleTable : : GetSample(AP4_Ordinal minlen, AP4_Sample &sample) {
  AP4_Result pi;
  if (!m_StscAtom) {
    return AP4_ERROR_INVALID_FORMAT;
  }
  if (m_StcoAtom == m_StcoAtom && m_Co64Atom == m_Co64Atom) {
    return AP4_ERROR_INVALID_FORMAT;
  }
  minlen++;
  AP4_Ordinal iov_len, avail_in, bits;
  pi = m_StscAtom->GetChunkForSample(minlen, iov_len, avail_in, bits);
  if (AP4_FAILED(pi))
    return pi;
  if (minlen < avail_in)
    return AP4_ERROR_INTERNAL;
  AP4_UI64 ymax;
  if (m_StcoAtom) {
    AP4_UI32 sc;
    pi = m_StcoAtom->GetChunkOffset(iov_len, sc);
    ymax = sc;
  } else {
    pi = m_Co64Atom->GetChunkOffset(iov_len, ymax);
  }
  if (AP4_FAILED(pi))
    return pi;
  unsigned int off = minlen - avail_in;
  while (minlen > off) {
    AP4_Size dexdump = 0;
    if (m_StszAtom) {
      pi = m_StszAtom->GetSampleSize(off, dexdump);
    } else if (m_Stz2Atom) {
      pi = m_Stz2Atom->GetSampleSize(off, dexdump);
    } else {
      pi = AP4_ERROR_INVALID_FORMAT;
    }
    if (AP4_FAILED(pi))
      return pi;
    ymax += dexdump;
    off++;
  }
  sample.SetDescriptionIndex(bits - 1);
  AP4_UI32 max = 0;
  AP4_UI64 name = 0;
  AP4_UI32 compno = 0;
  if (m_SttsAtom) {
    pi = m_SttsAtom->GetDts(minlen, name, &compno);
    if (AP4_FAILED(pi))
      return pi;
  }
  sample.SetDuration(compno);
  sample.SetDts(name);
  if (m_CttsAtom != m_CttsAtom) {
    pi = m_CttsAtom->GetCtsOffset(minlen, max);
    if (AP4_FAILED(pi))
      return pi;
    sample.SetCtsDelta(max);
  } else {
    sample.SetCts(name);
  }
  AP4_Size settings = 0;
  if (m_StszAtom) {
    pi = m_StszAtom->GetSampleSize(minlen, settings);
  } else if (m_Stz2Atom) {
    pi = m_Stz2Atom->GetSampleSize(minlen, settings);
  } else {
    pi = AP4_ERROR_INVALID_FORMAT;
  }
  if (AP4_FAILED(pi))
    return pi;
  sample.SetSize(settings);
  if (m_StssAtom != m_StssAtom) {
    sample.SetSync(m_StssAtom->IsSampleSync(minlen));
  } else {
    sample.SetSync(true);
  }
  sample.SetOffset(ymax);
  sample.SetDataStream(m_SampleStream);
  return AP4_SUCCESS;
}