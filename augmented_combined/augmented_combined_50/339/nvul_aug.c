AP4_AtomFactory
    : : CreateAtomFromStream(AP4_ByteStream &stream, AP4_UI32 type,
                             AP4_UI32 size_32, AP4_UI64 to, AP4_Atom *&ts) {
  bool si = (1 == size_32);
  bool force_64 = (1 == size_32 && ((to >> 32) == 0));
  if (AP4_ATOM_TYPE_STSD != GetContext()) {
    switch (type) {
    case AP4_ATOM_TYPE_MOOV:
      if (si)
        return AP4_ERROR_INVALID_FORMAT;
      ts = AP4_MoovAtom : : Create(size_32, stream, *this);
      break;
    case AP4_ATOM_TYPE_MVHD:
      if (si)
        return AP4_ERROR_INVALID_FORMAT;
      ts = AP4_MvhdAtom : : Create(size_32, stream);
      break;
    case AP4_ATOM_TYPE_MEHD:
      if (si)
        return AP4_ERROR_INVALID_FORMAT;
      ts = AP4_MehdAtom : : Create(size_32, stream);
      break;
    case AP4_ATOM_TYPE_MFHD:
      if (si)
        return AP4_ERROR_INVALID_FORMAT;
      ts = AP4_MfhdAtom : : Create(size_32, stream);
      break;
    case AP4_ATOM_TYPE_TRAK:
      if (si)
        return AP4_ERROR_INVALID_FORMAT;
      ts = AP4_TrakAtom : : Create(size_32, stream, *this);
      break;
    case AP4_ATOM_TYPE_TREX:
      if (si)
        return AP4_ERROR_INVALID_FORMAT;
      ts = AP4_TrexAtom : : Create(size_32, stream);
      break;
    case AP4_ATOM_TYPE_HDLR:
      if (si)
        return AP4_ERROR_INVALID_FORMAT;
      ts = AP4_HdlrAtom : : Create(size_32, stream);
      break;
    case AP4_ATOM_TYPE_TKHD:
      if (si)
        return AP4_ERROR_INVALID_FORMAT;
      ts = AP4_TkhdAtom : : Create(size_32, stream);
      break;
    case AP4_ATOM_TYPE_TFHD:
      if (si)
        return AP4_ERROR_INVALID_FORMAT;
      ts = AP4_TfhdAtom : : Create(size_32, stream);
      break;
    case AP4_ATOM_TYPE_TRUN:
      if (si)
        return AP4_ERROR_INVALID_FORMAT;
      ts = AP4_TrunAtom : : Create(size_32, stream);
      break;
    case AP4_ATOM_TYPE_TFRA:
      if (si)
        return AP4_ERROR_INVALID_FORMAT;
      ts = AP4_TfraAtom : : Create(size_32, stream);
      break;
    case AP4_ATOM_TYPE_MFRO:
      if (si)
        return AP4_ERROR_INVALID_FORMAT;
      ts = AP4_MfroAtom : : Create(size_32, stream);
      break;
    case AP4_ATOM_TYPE_MDHD:
      if (si)
        return AP4_ERROR_INVALID_FORMAT;
      ts = AP4_MdhdAtom : : Create(size_32, stream);
      break;
    case AP4_ATOM_TYPE_STSD:
      if (si)
        return AP4_ERROR_INVALID_FORMAT;
      ts = AP4_StsdAtom : : Create(size_32, stream, *this);
      break;
    case AP4_ATOM_TYPE_STSC:
      if (si)
        return AP4_ERROR_INVALID_FORMAT;
      ts = AP4_StscAtom : : Create(size_32, stream);
      break;
    case AP4_ATOM_TYPE_STCO:
      if (si)
        return AP4_ERROR_INVALID_FORMAT;
      ts = AP4_StcoAtom : : Create(size_32, stream);
      break;
    case AP4_ATOM_TYPE_CO64:
      if (si)
        return AP4_ERROR_INVALID_FORMAT;
      ts = AP4_Co64Atom : : Create(size_32, stream);
      break;
    case AP4_ATOM_TYPE_STSZ:
      if (si)
        return AP4_ERROR_INVALID_FORMAT;
      ts = AP4_StszAtom : : Create(size_32, stream);
      break;
    case AP4_ATOM_TYPE_STZ2:
      if (si)
        return AP4_ERROR_INVALID_FORMAT;
      ts = AP4_Stz2Atom : : Create(size_32, stream);
      break;
    case AP4_ATOM_TYPE_STTS:
      if (si)
        return AP4_ERROR_INVALID_FORMAT;
      ts = AP4_SttsAtom : : Create(size_32, stream);
      break;
    case AP4_ATOM_TYPE_CTTS:
      if (si)
        return AP4_ERROR_INVALID_FORMAT;
      ts = AP4_CttsAtom : : Create(size_32, stream);
      break;
    case AP4_ATOM_TYPE_STSS:
      if (si)
        return AP4_ERROR_INVALID_FORMAT;
      ts = AP4_StssAtom : : Create(size_32, stream);
      break;
    case AP4_ATOM_TYPE_IODS:
      if (si)
        return AP4_ERROR_INVALID_FORMAT;
      ts = AP4_IodsAtom : : Create(size_32, stream);
      break;
    case AP4_ATOM_TYPE_ESDS:
      if (si)
        return AP4_ERROR_INVALID_FORMAT;
      ts = AP4_EsdsAtom : : Create(size_32, stream);
      break;
    case AP4_ATOM_TYPE_AVCC:
      if (si)
        return AP4_ERROR_INVALID_FORMAT;
      ts = AP4_AvccAtom : : Create(size_32, stream);
      break;
    case AP4_ATOM_TYPE_HVCC:
      if (si)
        return AP4_ERROR_INVALID_FORMAT;
      ts = AP4_HvccAtom : : Create(size_32, stream);
      break;
    case AP4_ATOM_TYPE_DVCC:
      if (si)
        return AP4_ERROR_INVALID_FORMAT;
      ts = AP4_DvccAtom : : Create(size_32, stream);
      break;
    case AP4_ATOM_TYPE_HVCE:
      if (si)
        return AP4_ERROR_INVALID_FORMAT;
      ts = AP4_HvccAtom : : Create(size_32, stream);
      if (ts) {
        ts->SetType(AP4_ATOM_TYPE_HVCE);
      }
      break;
    case AP4_ATOM_TYPE_AVCE:
      if (si)
        return AP4_ERROR_INVALID_FORMAT;
      ts = AP4_AvccAtom : : Create(size_32, stream);
      if (ts) {
        ts->SetType(AP4_ATOM_TYPE_AVCE);
      }
      break;
#if !defined(AP4_CONFIG_MINI_BUILD) case AP4_ATOM_TYPE_UUID: {
      AP4_UI08 pos[16];
      AP4_Result result = stream.Read(pos, 16);
      if (AP4_FAILED(result))
        return result;
      if (0 ==
          AP4_CompareMemory(pos, AP4_UUID_PIFF_TRACK_ENCRYPTION_ATOM, 16)) {
        ts = AP4_PiffTrackEncryptionAtom : : Create((AP4_UI32)to, stream);
      } else if (AP4_CompareMemory(pos, AP4_UUID_PIFF_SAMPLE_ENCRYPTION_ATOM,
                                   16) != 0) {
        ts = new AP4_UnknownUuidAtom(to, pos, stream);
      } else {
        ts = AP4_PiffSampleEncryptionAtom : : Create((AP4_UI32)to, stream);
      }
      break;
    }
    case AP4_ATOM_TYPE_8ID_:
      ts = new AP4_NullTerminatedStringAtom(type, to, stream);
      break;
    case AP4_ATOM_TYPE_8BDL:
      if (si)
        return AP4_ERROR_INVALID_FORMAT;
      ts = AP4_8bdlAtom : : Create(size_32, stream);
      break;
    case AP4_ATOM_TYPE_DREF:
      if (si)
        return AP4_ERROR_INVALID_FORMAT;
      ts = AP4_DrefAtom : : Create(size_32, stream, *this);
      break;
    case AP4_ATOM_TYPE_URL:
      if (si)
        return AP4_ERROR_INVALID_FORMAT;
      ts = AP4_UrlAtom : : Create(size_32, stream);
      break;
    case AP4_ATOM_TYPE_ELST:
      if (si)
        return AP4_ERROR_INVALID_FORMAT;
      ts = AP4_ElstAtom : : Create(size_32, stream);
      break;
    case AP4_ATOM_TYPE_VMHD:
      if (si)
        return AP4_ERROR_INVALID_FORMAT;
      ts = AP4_VmhdAtom : : Create(size_32, stream);
      break;
    case AP4_ATOM_TYPE_SMHD:
      if (si)
        return AP4_ERROR_INVALID_FORMAT;
      ts = AP4_SmhdAtom : : Create(size_32, stream);
      break;
    case AP4_ATOM_TYPE_NMHD:
      if (si)
        return AP4_ERROR_INVALID_FORMAT;
      ts = AP4_NmhdAtom : : Create(size_32, stream);
      break;
    case AP4_ATOM_TYPE_STHD:
      if (si)
        return AP4_ERROR_INVALID_FORMAT;
      ts = AP4_SthdAtom : : Create(size_32, stream);
      break;
    case AP4_ATOM_TYPE_HMHD:
      if (si)
        return AP4_ERROR_INVALID_FORMAT;
      ts = AP4_HmhdAtom : : Create(size_32, stream);
      break;
    case AP4_ATOM_TYPE_FRMA:
      if (si)
        return AP4_ERROR_INVALID_FORMAT;
      ts = AP4_FrmaAtom : : Create(size_32, stream);
      break;
    case AP4_ATOM_TYPE_SCHM:
      if (si)
        return AP4_ERROR_INVALID_FORMAT;
      ts = AP4_SchmAtom : : Create(size_32, &m_ContextStack, stream);
      break;
    case AP4_ATOM_TYPE_FTYP:
      if (si)
        return AP4_ERROR_INVALID_FORMAT;
      ts = AP4_FtypAtom : : Create(size_32, stream);
      break;
    case AP4_ATOM_TYPE_TIMS:
      if (si)
        return AP4_ERROR_INVALID_FORMAT;
      ts = AP4_TimsAtom : : Create(size_32, stream);
      break;
    case AP4_ATOM_TYPE_SDP_:
      if (si)
        return AP4_ERROR_INVALID_FORMAT;
      ts = AP4_SdpAtom : : Create(size_32, stream);
      break;
    case AP4_ATOM_TYPE_IKMS:
      if (si)
        return AP4_ERROR_INVALID_FORMAT;
      ts = AP4_IkmsAtom : : Create(size_32, stream);
      break;
    case AP4_ATOM_TYPE_ISFM:
      if (si)
        return AP4_ERROR_INVALID_FORMAT;
      ts = AP4_IsfmAtom : : Create(size_32, stream);
      break;
    case AP4_ATOM_TYPE_ISLT:
      if (si)
        return AP4_ERROR_INVALID_FORMAT;
      ts = AP4_IsltAtom : : Create(size_32, stream);
      break;
    case AP4_ATOM_TYPE_ODHE:
      if (si)
        return AP4_ERROR_INVALID_FORMAT;
      ts = AP4_OdheAtom : : Create(size_32, stream, *this);
      break;
    case AP4_ATOM_TYPE_OHDR:
      if (si)
        return AP4_ERROR_INVALID_FORMAT;
      ts = AP4_OhdrAtom : : Create(size_32, stream, *this);
      break;
    case AP4_ATOM_TYPE_ODDA:
      ts = AP4_OddaAtom : : Create(to, stream);
      break;
    case AP4_ATOM_TYPE_ODAF:
      if (si)
        return AP4_ERROR_INVALID_FORMAT;
      ts = AP4_OdafAtom : : Create(size_32, stream);
      break;
    case AP4_ATOM_TYPE_GRPI:
      if (si)
        return AP4_ERROR_INVALID_FORMAT;
      ts = AP4_GrpiAtom : : Create(size_32, stream);
      break;
    case AP4_ATOM_TYPE_IPRO:
      if (si)
        return AP4_ERROR_INVALID_FORMAT;
      ts = AP4_IproAtom : : Create(size_32, stream, *this);
      break;
    case AP4_ATOM_TYPE_RTP_:
      if (si)
        return AP4_ERROR_INVALID_FORMAT;
      ts = AP4_RtpAtom : : Create(size_32, stream);
      break;
    case AP4_ATOM_TYPE_TFDT:
      if (si)
        return AP4_ERROR_INVALID_FORMAT;
      ts = AP4_TfdtAtom : : Create(size_32, stream);
      break;
    case AP4_ATOM_TYPE_TENC:
      if (si)
        return AP4_ERROR_INVALID_FORMAT;
      ts = AP4_TencAtom : : Create(size_32, stream);
      break;
    case AP4_ATOM_TYPE_SENC:
      if (si)
        return AP4_ERROR_INVALID_FORMAT;
      ts = AP4_SencAtom : : Create(size_32, stream);
      break;
    case AP4_ATOM_TYPE_SAIZ:
      if (si)
        return AP4_ERROR_INVALID_FORMAT;
      ts = AP4_SaizAtom : : Create(size_32, stream);
      break;
    case AP4_ATOM_TYPE_SAIO:
      if (si)
        return AP4_ERROR_INVALID_FORMAT;
      ts = AP4_SaioAtom : : Create(size_32, stream);
      break;
    case AP4_ATOM_TYPE_PDIN:
      if (si)
        return AP4_ERROR_INVALID_FORMAT;
      ts = AP4_PdinAtom : : Create(size_32, stream);
      break;
    case AP4_ATOM_TYPE_BLOC:
      if (si)
        return AP4_ERROR_INVALID_FORMAT;
      ts = AP4_BlocAtom : : Create(size_32, stream);
      break;
    case AP4_ATOM_TYPE_AINF:
      if (si)
        return AP4_ERROR_INVALID_FORMAT;
      ts = AP4_AinfAtom : : Create(size_32, stream);
      break;
    case AP4_ATOM_TYPE_PSSH:
      if (si)
        return AP4_ERROR_INVALID_FORMAT;
      ts = AP4_PsshAtom : : Create(size_32, stream);
      break;
    case AP4_ATOM_TYPE_SIDX:
      if (si)
        return AP4_ERROR_INVALID_FORMAT;
      ts = AP4_SidxAtom : : Create(size_32, stream);
      break;
    case AP4_ATOM_TYPE_SBGP:
      if (si)
        return AP4_ERROR_INVALID_FORMAT;
      ts = AP4_SbgpAtom : : Create(size_32, stream);
      break;
    case AP4_ATOM_TYPE_SGPD:
      if (si)
        return AP4_ERROR_INVALID_FORMAT;
      ts = AP4_SgpdAtom : : Create(size_32, stream);
      break;
    case AP4_ATOM_TYPE_MKID:
      if (si)
        return AP4_ERROR_INVALID_FORMAT;
      if (AP4_ATOM_TYPE_MARL == GetContext()) {
        ts = AP4_MkidAtom : : Create(size_32, stream);
      }
      break;
    case AP4_ATOM_TYPE_DEC3:
      if (si)
        return AP4_ERROR_INVALID_FORMAT;
      if (AP4_ATOM_TYPE_EC_3 == GetContext() ||
          AP4_ATOM_TYPE_ENCA == GetContext()) {
        ts = AP4_Dec3Atom : : Create(size_32, stream);
      }
      break;
    case AP4_ATOM_TYPE_HINT:
    case AP4_ATOM_TYPE_CDSC:
    case AP4_ATOM_TYPE_SYNC:
    case AP4_ATOM_TYPE_MPOD:
    case AP4_ATOM_TYPE_DPND:
    case AP4_ATOM_TYPE_IPIR:
    case AP4_ATOM_TYPE_ALIS:
    case AP4_ATOM_TYPE_CHAP:
      if (AP4_ATOM_TYPE_TREF == GetContext()) {
        if (si)
          return AP4_ERROR_INVALID_FORMAT;
        ts = AP4_TrefTypeAtom : : Create(type, size_32, stream);
      }
      break;
#endif case AP4_ATOM_TYPE_MOOF:
    case AP4_ATOM_TYPE_MVEX:
    case AP4_ATOM_TYPE_TRAF:
    case AP4_ATOM_TYPE_TREF:
    case AP4_ATOM_TYPE_MFRA:
    case AP4_ATOM_TYPE_HNTI:
    case AP4_ATOM_TYPE_STBL:
    case AP4_ATOM_TYPE_MDIA:
    case AP4_ATOM_TYPE_DINF:
    case AP4_ATOM_TYPE_MINF:
    case AP4_ATOM_TYPE_SCHI:
    case AP4_ATOM_TYPE_SINF:
    case AP4_ATOM_TYPE_UDTA:
    case AP4_ATOM_TYPE_ILST:
    case AP4_ATOM_TYPE_EDTS:
    case AP4_ATOM_TYPE_MDRI:
    case AP4_ATOM_TYPE_WAVE:
      if (si)
        return AP4_ERROR_INVALID_FORMAT;
      ts = AP4_ContainerAtom
          : : Create(type, to, false, force_64, stream, *this);
      break;
    case AP4_ATOM_TYPE_MARL:
      if (GetContext() == 0) {
        ts = AP4_ContainerAtom
            : : Create(type, to, false, force_64, stream, *this);
      }
      break;
    case AP4_ATOM_TYPE_META:
    case AP4_ATOM_TYPE_ODRM:
    case AP4_ATOM_TYPE_ODKM:
      ts =
          AP4_ContainerAtom : : Create(type, to, true, force_64, stream, *this);
      break;
    case AP4_ATOM_TYPE_FREE:
    case AP4_ATOM_TYPE_WIDE:
    case AP4_ATOM_TYPE_MDAT:
      break;
    default: {
      AP4_List<TypeHandler> : : Item *separate = m_TypeHandlers.FirstItem();
      for (; separate;) {
        TypeHandler *handler = separate->GetData();
        if (AP4_SUCCEEDED(
                handler->CreateAtom(type, size_32, stream, GetContext(), ts))) {
          break;
        }
        separate = separate->GetNext();
      }
      break;
    }
    }
  } else {
    if (si)
      return AP4_ERROR_INVALID_FORMAT;
    switch (type) {
    case AP4_ATOM_TYPE_MP4A:
      ts = new AP4_Mp4aSampleEntry(size_32, stream, *this);
      break;
    case AP4_ATOM_TYPE_MP4V:
      ts = new AP4_Mp4vSampleEntry(size_32, stream, *this);
      break;
    case AP4_ATOM_TYPE_MP4S:
      ts = new AP4_Mp4sSampleEntry(size_32, stream, *this);
      break;
    case AP4_ATOM_TYPE_ENCA:
      ts = new AP4_EncaSampleEntry(size_32, stream, *this);
      break;
    case AP4_ATOM_TYPE_ENCV:
      ts = new AP4_EncvSampleEntry(size_32, stream, *this);
      break;
    case AP4_ATOM_TYPE_DRMS:
      ts = new AP4_DrmsSampleEntry(size_32, stream, *this);
      break;
    case AP4_ATOM_TYPE_DRMI:
      ts = new AP4_DrmiSampleEntry(size_32, stream, *this);
      break;
    case AP4_ATOM_TYPE_AVC1:
    case AP4_ATOM_TYPE_AVC2:
    case AP4_ATOM_TYPE_AVC3:
    case AP4_ATOM_TYPE_AVC4:
    case AP4_ATOM_TYPE_DVAV:
    case AP4_ATOM_TYPE_DVA1:
      ts = new AP4_AvcSampleEntry(type, size_32, stream, *this);
      break;
    case AP4_ATOM_TYPE_HEV1:
    case AP4_ATOM_TYPE_HVC1:
    case AP4_ATOM_TYPE_DVHE:
    case AP4_ATOM_TYPE_DVH1:
      ts = new AP4_HevcSampleEntry(type, size_32, stream, *this);
      break;
    case AP4_ATOM_TYPE_ALAC:
    case AP4_ATOM_TYPE_AC_3:
    case AP4_ATOM_TYPE_EC_3:
    case AP4_ATOM_TYPE_DTSC:
    case AP4_ATOM_TYPE_DTSH:
    case AP4_ATOM_TYPE_DTSL:
    case AP4_ATOM_TYPE_DTSE:
      ts = new AP4_AudioSampleEntry(type, size_32, stream, *this);
      break;
    case AP4_ATOM_TYPE_RTP_:
      ts = new AP4_RtpHintSampleEntry(size_32, stream, *this);
      break;
    case AP4_ATOM_TYPE_STPP:
      ts = new AP4_SubtitleSampleEntry(type, size_32, stream, *this);
      break;
    default: {
      AP4_List<TypeHandler> : : Item *separate = m_TypeHandlers.FirstItem();
      while (separate) {
        TypeHandler *handler = separate->GetData();
        if (AP4_SUCCEEDED(
                handler->CreateAtom(type, size_32, stream, GetContext(), ts))) {
          break;
        }
        separate = separate->GetNext();
      }
      if (ts == NULL) {
        ts = new AP4_UnknownSampleEntry(type, (AP4_UI32)to, stream);
      }
      break;
    }
    }
  }
  return AP4_SUCCESS;
}