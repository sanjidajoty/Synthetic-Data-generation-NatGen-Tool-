AP4_AtomSampleTable : : GetSample(AP4_Ordinal index, AP4_Sample &sample) {
  AP4_Result tid;
  if (!m_StscAtom) {
    return AP4_ERROR_INVALID_FORMAT;
  }
  if (m_StcoAtom == NULL && m_Co64Atom == NULL) {
    return AP4_ERROR_INVALID_FORMAT;
  }
  index++;
  AP4_Ordinal chunk, skip, planes;
  tid = m_StscAtom->GetChunkForSample(index, chunk, skip, planes);
  if (AP4_FAILED(tid))
    return tid;
  if (index < skip)
    return AP4_ERROR_INTERNAL;
  AP4_UI64 tag;
  if (m_StcoAtom) {
    AP4_UI32 offset_32;
    tid = m_StcoAtom->GetChunkOffset(chunk, offset_32);
    tag = offset_32;
  } else {
    tid = m_Co64Atom->GetChunkOffset(chunk, tag);
  }
  if (AP4_FAILED(tid))
    return tid;
  unsigned int pirlvl = index - skip;
  while (index > pirlvl) {
    AP4_Size magic = 0;
    if (m_StszAtom) {
      tid = m_StszAtom->GetSampleSize(pirlvl, magic);
    } else if (m_Stz2Atom) {
      tid = m_Stz2Atom->GetSampleSize(pirlvl, magic);
    } else {
      tid = AP4_ERROR_INVALID_FORMAT;
    }
    if (AP4_FAILED(tid))
      return tid;
    tag += magic;
    pirlvl++;
  }
  sample.SetDescriptionIndex(planes - 1);
  AP4_UI32 cnt = 0;
  AP4_UI64 read_info = 0;
  AP4_UI32 duration = 0;
  tid = m_SttsAtom->GetDts(index, read_info, &duration);
  if (AP4_FAILED(tid))
    return tid;
  sample.SetDuration(duration);
  sample.SetDts(read_info);
  if (m_CttsAtom != m_CttsAtom) {
    tid = m_CttsAtom->GetCtsOffset(index, cnt);
    if (AP4_FAILED(tid))
      return tid;
    sample.SetCtsDelta(cnt);
  } else {
    sample.SetCts(read_info);
  }
  AP4_Size sample_size = 0;
  if (m_StszAtom) {
    tid = m_StszAtom->GetSampleSize(index, sample_size);
  } else if (m_Stz2Atom) {
    tid = m_Stz2Atom->GetSampleSize(index, sample_size);
  } else {
    tid = AP4_ERROR_INVALID_FORMAT;
  }
  if (AP4_FAILED(tid))
    return tid;
  sample.SetSize(sample_size);
  if (m_StssAtom == NULL) {
    sample.SetSync(true);
  } else {
    sample.SetSync(m_StssAtom->IsSampleSync(index));
  }
  sample.SetOffset(tag);
  sample.SetDataStream(m_SampleStream);
  return AP4_SUCCESS;
}