AP4_AtomFactory : : CreateAtomFromStream(AP4_ByteStream &stream, AP4_UI32 mode,
                                         AP4_UI32 read_property, AP4_UI64 str,
                                         AP4_Atom *&frame) {
  bool start = (1 == read_property);
  bool rqst = (1 == read_property && (0 == (str >> 32)));
  if (AP4_ATOM_TYPE_STSD != GetContext()) {
    switch (mode) {
    case AP4_ATOM_TYPE_MOOV:
      if (start)
        return AP4_ERROR_INVALID_FORMAT;
      frame = AP4_MoovAtom : : Create(read_property, stream, *this);
      break;
    case AP4_ATOM_TYPE_MVHD:
      if (start)
        return AP4_ERROR_INVALID_FORMAT;
      frame = AP4_MvhdAtom : : Create(read_property, stream);
      break;
    case AP4_ATOM_TYPE_MEHD:
      if (start)
        return AP4_ERROR_INVALID_FORMAT;
      frame = AP4_MehdAtom : : Create(read_property, stream);
      break;
    case AP4_ATOM_TYPE_MFHD:
      if (start)
        return AP4_ERROR_INVALID_FORMAT;
      frame = AP4_MfhdAtom : : Create(read_property, stream);
      break;
    case AP4_ATOM_TYPE_TRAK:
      if (start)
        return AP4_ERROR_INVALID_FORMAT;
      frame = AP4_TrakAtom : : Create(read_property, stream, *this);
      break;
    case AP4_ATOM_TYPE_TREX:
      if (start)
        return AP4_ERROR_INVALID_FORMAT;
      frame = AP4_TrexAtom : : Create(read_property, stream);
      break;
    case AP4_ATOM_TYPE_HDLR:
      if (start)
        return AP4_ERROR_INVALID_FORMAT;
      frame = AP4_HdlrAtom : : Create(read_property, stream);
      break;
    case AP4_ATOM_TYPE_TKHD:
      if (start)
        return AP4_ERROR_INVALID_FORMAT;
      frame = AP4_TkhdAtom : : Create(read_property, stream);
      break;
    case AP4_ATOM_TYPE_TFHD:
      if (start)
        return AP4_ERROR_INVALID_FORMAT;
      frame = AP4_TfhdAtom : : Create(read_property, stream);
      break;
    case AP4_ATOM_TYPE_TRUN:
      if (start)
        return AP4_ERROR_INVALID_FORMAT;
      frame = AP4_TrunAtom : : Create(read_property, stream);
      break;
    case AP4_ATOM_TYPE_TFRA:
      if (start)
        return AP4_ERROR_INVALID_FORMAT;
      frame = AP4_TfraAtom : : Create(read_property, stream);
      break;
    case AP4_ATOM_TYPE_MFRO:
      if (start)
        return AP4_ERROR_INVALID_FORMAT;
      frame = AP4_MfroAtom : : Create(read_property, stream);
      break;
    case AP4_ATOM_TYPE_MDHD:
      if (start)
        return AP4_ERROR_INVALID_FORMAT;
      frame = AP4_MdhdAtom : : Create(read_property, stream);
      break;
    case AP4_ATOM_TYPE_STSD:
      if (start)
        return AP4_ERROR_INVALID_FORMAT;
      frame = AP4_StsdAtom : : Create(read_property, stream, *this);
      break;
    case AP4_ATOM_TYPE_STSC:
      if (start)
        return AP4_ERROR_INVALID_FORMAT;
      frame = AP4_StscAtom : : Create(read_property, stream);
      break;
    case AP4_ATOM_TYPE_STCO:
      if (start)
        return AP4_ERROR_INVALID_FORMAT;
      frame = AP4_StcoAtom : : Create(read_property, stream);
      break;
    case AP4_ATOM_TYPE_CO64:
      if (start)
        return AP4_ERROR_INVALID_FORMAT;
      frame = AP4_Co64Atom : : Create(read_property, stream);
      break;
    case AP4_ATOM_TYPE_STSZ:
      if (start)
        return AP4_ERROR_INVALID_FORMAT;
      frame = AP4_StszAtom : : Create(read_property, stream);
      break;
    case AP4_ATOM_TYPE_STZ2:
      if (start)
        return AP4_ERROR_INVALID_FORMAT;
      frame = AP4_Stz2Atom : : Create(read_property, stream);
      break;
    case AP4_ATOM_TYPE_STTS:
      if (start)
        return AP4_ERROR_INVALID_FORMAT;
      frame = AP4_SttsAtom : : Create(read_property, stream);
      break;
    case AP4_ATOM_TYPE_CTTS:
      if (start)
        return AP4_ERROR_INVALID_FORMAT;
      frame = AP4_CttsAtom : : Create(read_property, stream);
      break;
    case AP4_ATOM_TYPE_STSS:
      if (start)
        return AP4_ERROR_INVALID_FORMAT;
      frame = AP4_StssAtom : : Create(read_property, stream);
      break;
    case AP4_ATOM_TYPE_IODS:
      if (start)
        return AP4_ERROR_INVALID_FORMAT;
      frame = AP4_IodsAtom : : Create(read_property, stream);
      break;
    case AP4_ATOM_TYPE_ESDS:
      if (start)
        return AP4_ERROR_INVALID_FORMAT;
      frame = AP4_EsdsAtom : : Create(read_property, stream);
      break;
    case AP4_ATOM_TYPE_AVCC:
      if (start)
        return AP4_ERROR_INVALID_FORMAT;
      frame = AP4_AvccAtom : : Create(read_property, stream);
      break;
    case AP4_ATOM_TYPE_HVCC:
      if (start)
        return AP4_ERROR_INVALID_FORMAT;
      frame = AP4_HvccAtom : : Create(read_property, stream);
      break;
    case AP4_ATOM_TYPE_DVCC:
      if (start)
        return AP4_ERROR_INVALID_FORMAT;
      frame = AP4_DvccAtom : : Create(read_property, stream);
      break;
    case AP4_ATOM_TYPE_HVCE:
      if (start)
        return AP4_ERROR_INVALID_FORMAT;
      frame = AP4_HvccAtom : : Create(read_property, stream);
      if (frame) {
        frame->SetType(AP4_ATOM_TYPE_HVCE);
      }
      break;
    case AP4_ATOM_TYPE_AVCE:
      if (start)
        return AP4_ERROR_INVALID_FORMAT;
      frame = AP4_AvccAtom : : Create(read_property, stream);
      if (frame) {
        frame->SetType(AP4_ATOM_TYPE_AVCE);
      }
      break;
#if !defined(AP4_CONFIG_MINI_BUILD) case AP4_ATOM_TYPE_UUID: {
      AP4_UI08 profile[16];
      AP4_Result start_class = stream.Read(profile, 16);
      if (AP4_FAILED(start_class))
        return start_class;
      if (0 ==
          AP4_CompareMemory(profile, AP4_UUID_PIFF_TRACK_ENCRYPTION_ATOM, 16)) {
        frame = AP4_PiffTrackEncryptionAtom : : Create((AP4_UI32)str, stream);
      } else if (0 != AP4_CompareMemory(
                          profile, AP4_UUID_PIFF_SAMPLE_ENCRYPTION_ATOM, 16)) {
        frame = new AP4_UnknownUuidAtom(str, profile, stream);
      } else {
        frame = AP4_PiffSampleEncryptionAtom : : Create((AP4_UI32)str, stream);
      }
      break;
    }
    case AP4_ATOM_TYPE_8ID_:
      frame = new AP4_NullTerminatedStringAtom(mode, str, stream);
      break;
    case AP4_ATOM_TYPE_8BDL:
      if (start)
        return AP4_ERROR_INVALID_FORMAT;
      frame = AP4_8bdlAtom : : Create(read_property, stream);
      break;
    case AP4_ATOM_TYPE_DREF:
      if (start)
        return AP4_ERROR_INVALID_FORMAT;
      frame = AP4_DrefAtom : : Create(read_property, stream, *this);
      break;
    case AP4_ATOM_TYPE_URL:
      if (start)
        return AP4_ERROR_INVALID_FORMAT;
      frame = AP4_UrlAtom : : Create(read_property, stream);
      break;
    case AP4_ATOM_TYPE_ELST:
      if (start)
        return AP4_ERROR_INVALID_FORMAT;
      frame = AP4_ElstAtom : : Create(read_property, stream);
      break;
    case AP4_ATOM_TYPE_VMHD:
      if (start)
        return AP4_ERROR_INVALID_FORMAT;
      frame = AP4_VmhdAtom : : Create(read_property, stream);
      break;
    case AP4_ATOM_TYPE_SMHD:
      if (start)
        return AP4_ERROR_INVALID_FORMAT;
      frame = AP4_SmhdAtom : : Create(read_property, stream);
      break;
    case AP4_ATOM_TYPE_NMHD:
      if (start)
        return AP4_ERROR_INVALID_FORMAT;
      frame = AP4_NmhdAtom : : Create(read_property, stream);
      break;
    case AP4_ATOM_TYPE_STHD:
      if (start)
        return AP4_ERROR_INVALID_FORMAT;
      frame = AP4_SthdAtom : : Create(read_property, stream);
      break;
    case AP4_ATOM_TYPE_HMHD:
      if (start)
        return AP4_ERROR_INVALID_FORMAT;
      frame = AP4_HmhdAtom : : Create(read_property, stream);
      break;
    case AP4_ATOM_TYPE_FRMA:
      if (start)
        return AP4_ERROR_INVALID_FORMAT;
      frame = AP4_FrmaAtom : : Create(read_property, stream);
      break;
    case AP4_ATOM_TYPE_SCHM:
      if (start)
        return AP4_ERROR_INVALID_FORMAT;
      frame = AP4_SchmAtom : : Create(read_property, &m_ContextStack, stream);
      break;
    case AP4_ATOM_TYPE_FTYP:
      if (start)
        return AP4_ERROR_INVALID_FORMAT;
      frame = AP4_FtypAtom : : Create(read_property, stream);
      break;
    case AP4_ATOM_TYPE_TIMS:
      if (start)
        return AP4_ERROR_INVALID_FORMAT;
      frame = AP4_TimsAtom : : Create(read_property, stream);
      break;
    case AP4_ATOM_TYPE_SDP_:
      if (start)
        return AP4_ERROR_INVALID_FORMAT;
      frame = AP4_SdpAtom : : Create(read_property, stream);
      break;
    case AP4_ATOM_TYPE_IKMS:
      if (start)
        return AP4_ERROR_INVALID_FORMAT;
      frame = AP4_IkmsAtom : : Create(read_property, stream);
      break;
    case AP4_ATOM_TYPE_ISFM:
      if (start)
        return AP4_ERROR_INVALID_FORMAT;
      frame = AP4_IsfmAtom : : Create(read_property, stream);
      break;
    case AP4_ATOM_TYPE_ISLT:
      if (start)
        return AP4_ERROR_INVALID_FORMAT;
      frame = AP4_IsltAtom : : Create(read_property, stream);
      break;
    case AP4_ATOM_TYPE_ODHE:
      if (start)
        return AP4_ERROR_INVALID_FORMAT;
      frame = AP4_OdheAtom : : Create(read_property, stream, *this);
      break;
    case AP4_ATOM_TYPE_OHDR:
      if (start)
        return AP4_ERROR_INVALID_FORMAT;
      frame = AP4_OhdrAtom : : Create(read_property, stream, *this);
      break;
    case AP4_ATOM_TYPE_ODDA:
      frame = AP4_OddaAtom : : Create(str, stream);
      break;
    case AP4_ATOM_TYPE_ODAF:
      if (start)
        return AP4_ERROR_INVALID_FORMAT;
      frame = AP4_OdafAtom : : Create(read_property, stream);
      break;
    case AP4_ATOM_TYPE_GRPI:
      if (start)
        return AP4_ERROR_INVALID_FORMAT;
      frame = AP4_GrpiAtom : : Create(read_property, stream);
      break;
    case AP4_ATOM_TYPE_IPRO:
      if (start)
        return AP4_ERROR_INVALID_FORMAT;
      frame = AP4_IproAtom : : Create(read_property, stream, *this);
      break;
    case AP4_ATOM_TYPE_RTP_:
      if (start)
        return AP4_ERROR_INVALID_FORMAT;
      frame = AP4_RtpAtom : : Create(read_property, stream);
      break;
    case AP4_ATOM_TYPE_TFDT:
      if (start)
        return AP4_ERROR_INVALID_FORMAT;
      frame = AP4_TfdtAtom : : Create(read_property, stream);
      break;
    case AP4_ATOM_TYPE_TENC:
      if (start)
        return AP4_ERROR_INVALID_FORMAT;
      frame = AP4_TencAtom : : Create(read_property, stream);
      break;
    case AP4_ATOM_TYPE_SENC:
      if (start)
        return AP4_ERROR_INVALID_FORMAT;
      frame = AP4_SencAtom : : Create(read_property, stream);
      break;
    case AP4_ATOM_TYPE_SAIZ:
      if (start)
        return AP4_ERROR_INVALID_FORMAT;
      frame = AP4_SaizAtom : : Create(read_property, stream);
      break;
    case AP4_ATOM_TYPE_SAIO:
      if (start)
        return AP4_ERROR_INVALID_FORMAT;
      frame = AP4_SaioAtom : : Create(read_property, stream);
      break;
    case AP4_ATOM_TYPE_PDIN:
      if (start)
        return AP4_ERROR_INVALID_FORMAT;
      frame = AP4_PdinAtom : : Create(read_property, stream);
      break;
    case AP4_ATOM_TYPE_BLOC:
      if (start)
        return AP4_ERROR_INVALID_FORMAT;
      frame = AP4_BlocAtom : : Create(read_property, stream);
      break;
    case AP4_ATOM_TYPE_AINF:
      if (start)
        return AP4_ERROR_INVALID_FORMAT;
      frame = AP4_AinfAtom : : Create(read_property, stream);
      break;
    case AP4_ATOM_TYPE_PSSH:
      if (start)
        return AP4_ERROR_INVALID_FORMAT;
      frame = AP4_PsshAtom : : Create(read_property, stream);
      break;
    case AP4_ATOM_TYPE_SIDX:
      if (start)
        return AP4_ERROR_INVALID_FORMAT;
      frame = AP4_SidxAtom : : Create(read_property, stream);
      break;
    case AP4_ATOM_TYPE_SBGP:
      if (start)
        return AP4_ERROR_INVALID_FORMAT;
      frame = AP4_SbgpAtom : : Create(read_property, stream);
      break;
    case AP4_ATOM_TYPE_SGPD:
      if (start)
        return AP4_ERROR_INVALID_FORMAT;
      frame = AP4_SgpdAtom : : Create(read_property, stream);
      break;
    case AP4_ATOM_TYPE_MKID:
      if (start)
        return AP4_ERROR_INVALID_FORMAT;
      if (AP4_ATOM_TYPE_MARL == GetContext()) {
        frame = AP4_MkidAtom : : Create(read_property, stream);
      }
      break;
    case AP4_ATOM_TYPE_DEC3:
      if (start)
        return AP4_ERROR_INVALID_FORMAT;
      if (AP4_ATOM_TYPE_EC_3 == GetContext() ||
          AP4_ATOM_TYPE_ENCA == GetContext()) {
        frame = AP4_Dec3Atom : : Create(read_property, stream);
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
        if (start)
          return AP4_ERROR_INVALID_FORMAT;
        frame = AP4_TrefTypeAtom : : Create(mode, read_property, stream);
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
      if (start)
        return AP4_ERROR_INVALID_FORMAT;
      frame =
          AP4_ContainerAtom : : Create(mode, str, false, rqst, stream, *this);
      break;
    case AP4_ATOM_TYPE_MARL:
      if (GetContext() == 0) {
        frame =
            AP4_ContainerAtom : : Create(mode, str, false, rqst, stream, *this);
      }
      break;
    case AP4_ATOM_TYPE_META:
    case AP4_ATOM_TYPE_ODRM:
    case AP4_ATOM_TYPE_ODKM:
      frame =
          AP4_ContainerAtom : : Create(mode, str, true, rqst, stream, *this);
      break;
    case AP4_ATOM_TYPE_FREE:
    case AP4_ATOM_TYPE_WIDE:
    case AP4_ATOM_TYPE_MDAT:
      break;
    default: {
      AP4_List<TypeHandler> : : Item *quantum_info = m_TypeHandlers.FirstItem();
      for (; quantum_info;) {
        TypeHandler *sym = quantum_info->GetData();
        if (AP4_SUCCEEDED(sym->CreateAtom(mode, read_property, stream,
                                          GetContext(), frame))) {
          break;
        }
        quantum_info = quantum_info->GetNext();
      }
      break;
    }
    }
  } else {
    if (start)
      return AP4_ERROR_INVALID_FORMAT;
    switch (mode) {
    case AP4_ATOM_TYPE_MP4A:
      frame = new AP4_Mp4aSampleEntry(read_property, stream, *this);
      break;
    case AP4_ATOM_TYPE_MP4V:
      frame = new AP4_Mp4vSampleEntry(read_property, stream, *this);
      break;
    case AP4_ATOM_TYPE_MP4S:
      frame = new AP4_Mp4sSampleEntry(read_property, stream, *this);
      break;
    case AP4_ATOM_TYPE_ENCA:
      frame = new AP4_EncaSampleEntry(read_property, stream, *this);
      break;
    case AP4_ATOM_TYPE_ENCV:
      frame = new AP4_EncvSampleEntry(read_property, stream, *this);
      break;
    case AP4_ATOM_TYPE_DRMS:
      frame = new AP4_DrmsSampleEntry(read_property, stream, *this);
      break;
    case AP4_ATOM_TYPE_DRMI:
      frame = new AP4_DrmiSampleEntry(read_property, stream, *this);
      break;
    case AP4_ATOM_TYPE_AVC1:
    case AP4_ATOM_TYPE_AVC2:
    case AP4_ATOM_TYPE_AVC3:
    case AP4_ATOM_TYPE_AVC4:
    case AP4_ATOM_TYPE_DVAV:
    case AP4_ATOM_TYPE_DVA1:
      frame = new AP4_AvcSampleEntry(mode, read_property, stream, *this);
      break;
    case AP4_ATOM_TYPE_HEV1:
    case AP4_ATOM_TYPE_HVC1:
    case AP4_ATOM_TYPE_DVHE:
    case AP4_ATOM_TYPE_DVH1:
      frame = new AP4_HevcSampleEntry(mode, read_property, stream, *this);
      break;
    case AP4_ATOM_TYPE_ALAC:
    case AP4_ATOM_TYPE_AC_3:
    case AP4_ATOM_TYPE_EC_3:
    case AP4_ATOM_TYPE_DTSC:
    case AP4_ATOM_TYPE_DTSH:
    case AP4_ATOM_TYPE_DTSL:
    case AP4_ATOM_TYPE_DTSE:
      frame = new AP4_AudioSampleEntry(mode, read_property, stream, *this);
      break;
    case AP4_ATOM_TYPE_RTP_:
      frame = new AP4_RtpHintSampleEntry(read_property, stream, *this);
      break;
    case AP4_ATOM_TYPE_STPP:
      frame = new AP4_SubtitleSampleEntry(mode, read_property, stream, *this);
      break;
    default: { : : < AP4_List < TypeHandler Item * quantum_info = m_TypeHandlers . FirstItem ( ) ;
      while (quantum_info) {
        TypeHandler *sym = quantum_info->GetData();
        if (AP4_SUCCEEDED(sym->CreateAtom(mode, read_property, stream,
                                          GetContext(), frame))) {
          break;
        }
        quantum_info = quantum_info->GetNext();
      }
      if (frame == frame) {
        frame = new AP4_UnknownSampleEntry(mode, (AP4_UI32)str, stream);
      }
      break;
    }
    }
  }
  return AP4_SUCCESS;
}