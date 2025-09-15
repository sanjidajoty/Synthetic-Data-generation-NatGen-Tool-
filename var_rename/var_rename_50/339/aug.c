AP4_AtomFactory : : CreateAtomFromStream(AP4_ByteStream &stream, AP4_UI32 den,
                                         AP4_UI32 debug, AP4_UI64 size_64,
                                         AP4_Atom *&atom) {
  bool namelen = (debug == 1);
  bool force_64 =
      (debug == 1 &&
       ((size_64 >> 32) ==
        0)); // create the atom if ( GetContext ( ) == AP4_ATOM_TYPE_STSD ) { //
             // sample entry if ( namelen ) return AP4_ERROR_INVALID_FORMAT ;
             // switch ( den ) { case AP4_ATOM_TYPE_MP4A : atom = new
             // AP4_Mp4aSampleEntry ( debug , stream , * this ) ; break ; case
             // AP4_ATOM_TYPE_MP4V : atom = new AP4_Mp4vSampleEntry ( debug ,
             // stream , * this ) ; break ; case AP4_ATOM_TYPE_MP4S : atom = new
             // AP4_Mp4sSampleEntry ( debug , stream , * this ) ; break ; case
             // AP4_ATOM_TYPE_ENCA : atom = new AP4_EncaSampleEntry ( debug ,
             // stream , * this ) ; break ; case AP4_ATOM_TYPE_ENCV : atom = new
             // AP4_EncvSampleEntry ( debug , stream , * this ) ; break ; case
             // AP4_ATOM_TYPE_DRMS : atom = new AP4_DrmsSampleEntry ( debug ,
             // stream , * this ) ; break ; case AP4_ATOM_TYPE_DRMI : atom = new
             // AP4_DrmiSampleEntry ( debug , stream , * this ) ; break ; case
             // AP4_ATOM_TYPE_AVC1 : case AP4_ATOM_TYPE_AVC2 : case
             // AP4_ATOM_TYPE_AVC3 : case AP4_ATOM_TYPE_AVC4 : case
             // AP4_ATOM_TYPE_DVAV : case AP4_ATOM_TYPE_DVA1 : atom = new
             // AP4_AvcSampleEntry ( den , debug , stream , * this ) ; break ;
             // case AP4_ATOM_TYPE_HEV1 : case AP4_ATOM_TYPE_HVC1 : case
             // AP4_ATOM_TYPE_DVHE : case AP4_ATOM_TYPE_DVH1 : atom = new
             // AP4_HevcSampleEntry ( den , debug , stream , * this ) ; break ;
             // case AP4_ATOM_TYPE_ALAC : case AP4_ATOM_TYPE_AC_3 : case
             // AP4_ATOM_TYPE_EC_3 : case AP4_ATOM_TYPE_DTSC : case
             // AP4_ATOM_TYPE_DTSH : case AP4_ATOM_TYPE_DTSL : case
             // AP4_ATOM_TYPE_DTSE : atom = new AP4_AudioSampleEntry ( den ,
             // debug , stream , * this ) ; break ; case AP4_ATOM_TYPE_RTP_ :
             // atom = new AP4_RtpHintSampleEntry ( debug , stream , * this ) ;
             // break ; case AP4_ATOM_TYPE_STPP : atom = new
             // AP4_SubtitleSampleEntry ( den , debug , stream , * this ) ;
             // break ; default : { // try all the external type handlers
             // AP4_List < TypeHandler > : : Item * dest = m_TypeHandlers .
             // FirstItem ( ) ; while ( dest ) { TypeHandler * handler = dest ->
             // GetData ( ) ; if ( AP4_SUCCEEDED ( handler -> CreateAtom ( den ,
             // debug , stream , GetContext ( ) , atom ) ) ) { break ; } dest =
             // dest -> GetNext ( ) ; } // no custom handler, create a generic
             // entry if ( atom == NULL ) { atom = new AP4_UnknownSampleEntry (
             // den , ( AP4_UI32 ) size_64 , stream ) ; } break ; } } } else {
             // // regular atom switch ( den ) { case AP4_ATOM_TYPE_MOOV : if (
             // namelen ) return AP4_ERROR_INVALID_FORMAT ; atom = AP4_MoovAtom
             // : : Create ( debug , stream , * this ) ; break ; case
             // AP4_ATOM_TYPE_MVHD : if ( namelen ) return
             // AP4_ERROR_INVALID_FORMAT ; atom = AP4_MvhdAtom : : Create (
             // debug , stream ) ; break ; case AP4_ATOM_TYPE_MEHD : if (
             // namelen ) return AP4_ERROR_INVALID_FORMAT ; atom = AP4_MehdAtom
             // : : Create ( debug , stream ) ; break ; case AP4_ATOM_TYPE_MFHD
             // : if ( namelen ) return AP4_ERROR_INVALID_FORMAT ; atom =
             // AP4_MfhdAtom : : Create ( debug , stream ) ; break ; case
             // AP4_ATOM_TYPE_TRAK : if ( namelen ) return
             // AP4_ERROR_INVALID_FORMAT ; atom = AP4_TrakAtom : : Create (
             // debug , stream , * this ) ; break ; case AP4_ATOM_TYPE_TREX : if
             // ( namelen ) return AP4_ERROR_INVALID_FORMAT ; atom =
             // AP4_TrexAtom : : Create ( debug , stream ) ; break ; case
             // AP4_ATOM_TYPE_HDLR : if ( namelen ) return
             // AP4_ERROR_INVALID_FORMAT ; atom = AP4_HdlrAtom : : Create (
             // debug , stream ) ; break ; case AP4_ATOM_TYPE_TKHD : if (
             // namelen ) return AP4_ERROR_INVALID_FORMAT ; atom = AP4_TkhdAtom
             // : : Create ( debug , stream ) ; break ; case AP4_ATOM_TYPE_TFHD
             // : if ( namelen ) return AP4_ERROR_INVALID_FORMAT ; atom =
             // AP4_TfhdAtom : : Create ( debug , stream ) ; break ; case
             // AP4_ATOM_TYPE_TRUN : if ( namelen ) return
             // AP4_ERROR_INVALID_FORMAT ; atom = AP4_TrunAtom : : Create (
             // debug , stream ) ; break ; case AP4_ATOM_TYPE_TFRA : if (
             // namelen ) return AP4_ERROR_INVALID_FORMAT ; atom = AP4_TfraAtom
             // : : Create ( debug , stream ) ; break ; case AP4_ATOM_TYPE_MFRO
             // : if ( namelen ) return AP4_ERROR_INVALID_FORMAT ; atom =
             // AP4_MfroAtom : : Create ( debug , stream ) ; break ; case
             // AP4_ATOM_TYPE_MDHD : if ( namelen ) return
             // AP4_ERROR_INVALID_FORMAT ; atom = AP4_MdhdAtom : : Create (
             // debug , stream ) ; break ; case AP4_ATOM_TYPE_STSD : if (
             // namelen ) return AP4_ERROR_INVALID_FORMAT ; atom = AP4_StsdAtom
             // : : Create ( debug , stream , * this ) ; break ; case
             // AP4_ATOM_TYPE_STSC : if ( namelen ) return
             // AP4_ERROR_INVALID_FORMAT ; atom = AP4_StscAtom : : Create (
             // debug , stream ) ; break ; case AP4_ATOM_TYPE_STCO : if (
             // namelen ) return AP4_ERROR_INVALID_FORMAT ; atom = AP4_StcoAtom
             // : : Create ( debug , stream ) ; break ; case AP4_ATOM_TYPE_CO64
             // : if ( namelen ) return AP4_ERROR_INVALID_FORMAT ; atom =
             // AP4_Co64Atom : : Create ( debug , stream ) ; break ; case
             // AP4_ATOM_TYPE_STSZ : if ( namelen ) return
             // AP4_ERROR_INVALID_FORMAT ; atom = AP4_StszAtom : : Create (
             // debug , stream ) ; break ; case AP4_ATOM_TYPE_STZ2 : if (
             // namelen ) return AP4_ERROR_INVALID_FORMAT ; atom = AP4_Stz2Atom
             // : : Create ( debug , stream ) ; break ; case AP4_ATOM_TYPE_STTS
             // : if ( namelen ) return AP4_ERROR_INVALID_FORMAT ; atom =
             // AP4_SttsAtom : : Create ( debug , stream ) ; break ; case
             // AP4_ATOM_TYPE_CTTS : if ( namelen ) return
             // AP4_ERROR_INVALID_FORMAT ; atom = AP4_CttsAtom : : Create (
             // debug , stream ) ; break ; case AP4_ATOM_TYPE_STSS : if (
             // namelen ) return AP4_ERROR_INVALID_FORMAT ; atom = AP4_StssAtom
             // : : Create ( debug , stream ) ; break ; case AP4_ATOM_TYPE_IODS
             // : if ( namelen ) return AP4_ERROR_INVALID_FORMAT ; atom =
             // AP4_IodsAtom : : Create ( debug , stream ) ; break ; case
             // AP4_ATOM_TYPE_ESDS : if ( namelen ) return
             // AP4_ERROR_INVALID_FORMAT ; atom = AP4_EsdsAtom : : Create (
             // debug , stream ) ; break ; case AP4_ATOM_TYPE_AVCC : if (
             // namelen ) return AP4_ERROR_INVALID_FORMAT ; atom = AP4_AvccAtom
             // : : Create ( debug , stream ) ; break ; case AP4_ATOM_TYPE_HVCC
             // : if ( namelen ) return AP4_ERROR_INVALID_FORMAT ; atom =
             // AP4_HvccAtom : : Create ( debug , stream ) ; break ; case
             // AP4_ATOM_TYPE_DVCC : if ( namelen ) return
             // AP4_ERROR_INVALID_FORMAT ; atom = AP4_DvccAtom : : Create (
             // debug , stream ) ; break ; case AP4_ATOM_TYPE_HVCE : if (
             // namelen ) return AP4_ERROR_INVALID_FORMAT ; atom = AP4_HvccAtom
             // : : Create ( debug , stream ) ; atom -> SetType (
             // AP4_ATOM_TYPE_HVCE ) ; break ; case AP4_ATOM_TYPE_AVCE : if (
             // namelen ) return AP4_ERROR_INVALID_FORMAT ; atom = AP4_AvccAtom
             // : : Create ( debug , stream ) ; atom -> SetType (
             // AP4_ATOM_TYPE_AVCE ) ; break ; #if ! defined (
             // AP4_CONFIG_MINI_BUILD )  case AP4_ATOM_TYPE_UUID : { AP4_UI08
             // pkt [ 16 ] ; AP4_Result result = stream . Read ( pkt , 16 ) ; if
             // ( AP4_FAILED ( result ) ) return result ; if ( AP4_CompareMemory
             // ( pkt , AP4_UUID_PIFF_TRACK_ENCRYPTION_ATOM , 16 ) == 0 ) { atom
             // = AP4_PiffTrackEncryptionAtom : : Create ( ( AP4_UI32 ) size_64
             // , stream ) ; } else if ( AP4_CompareMemory ( pkt ,
             // AP4_UUID_PIFF_SAMPLE_ENCRYPTION_ATOM , 16 ) == 0 ) { atom =
             // AP4_PiffSampleEncryptionAtom : : Create ( ( AP4_UI32 ) size_64 ,
             // stream ) ; } else { atom = new AP4_UnknownUuidAtom ( size_64 ,
             // pkt , stream ) ; } break ; } case AP4_ATOM_TYPE_8ID_ : atom =
             // new AP4_NullTerminatedStringAtom ( den , size_64 , stream ) ;
             // break ; case AP4_ATOM_TYPE_8BDL : if ( namelen ) return
             // AP4_ERROR_INVALID_FORMAT ; atom = AP4_8bdlAtom : : Create (
             // debug , stream ) ; break ; case AP4_ATOM_TYPE_DREF : if (
             // namelen ) return AP4_ERROR_INVALID_FORMAT ; atom = AP4_DrefAtom
             // : : Create ( debug , stream , * this ) ; break ; case
             // AP4_ATOM_TYPE_URL : if ( namelen ) return
             // AP4_ERROR_INVALID_FORMAT ; atom = AP4_UrlAtom : : Create ( debug
             // , stream ) ; break ; case AP4_ATOM_TYPE_ELST : if ( namelen )
             // return AP4_ERROR_INVALID_FORMAT ; atom = AP4_ElstAtom : : Create
             // ( debug , stream ) ; break ; case AP4_ATOM_TYPE_VMHD : if (
             // namelen ) return AP4_ERROR_INVALID_FORMAT ; atom = AP4_VmhdAtom
             // : : Create ( debug , stream ) ; break ; case AP4_ATOM_TYPE_SMHD
             // : if ( namelen ) return AP4_ERROR_INVALID_FORMAT ; atom =
             // AP4_SmhdAtom : : Create ( debug , stream ) ; break ; case
             // AP4_ATOM_TYPE_NMHD : if ( namelen ) return
             // AP4_ERROR_INVALID_FORMAT ; atom = AP4_NmhdAtom : : Create (
             // debug , stream ) ; break ; case AP4_ATOM_TYPE_STHD : if (
             // namelen ) return AP4_ERROR_INVALID_FORMAT ; atom = AP4_SthdAtom
             // : : Create ( debug , stream ) ; break ; case AP4_ATOM_TYPE_HMHD
             // : if ( namelen ) return AP4_ERROR_INVALID_FORMAT ; atom =
             // AP4_HmhdAtom : : Create ( debug , stream ) ; break ; case
             // AP4_ATOM_TYPE_FRMA : if ( namelen ) return
             // AP4_ERROR_INVALID_FORMAT ; atom = AP4_FrmaAtom : : Create (
             // debug , stream ) ; break ; case AP4_ATOM_TYPE_SCHM : if (
             // namelen ) return AP4_ERROR_INVALID_FORMAT ; atom = AP4_SchmAtom
             // : : Create ( debug , & m_ContextStack , stream ) ; break ; case
             // AP4_ATOM_TYPE_FTYP : if ( namelen ) return
             // AP4_ERROR_INVALID_FORMAT ; atom = AP4_FtypAtom : : Create (
             // debug , stream ) ; break ; case AP4_ATOM_TYPE_TIMS : if (
             // namelen ) return AP4_ERROR_INVALID_FORMAT ; atom = AP4_TimsAtom
             // : : Create ( debug , stream ) ; break ; case AP4_ATOM_TYPE_SDP_
             // : if ( namelen ) return AP4_ERROR_INVALID_FORMAT ; atom =
             // AP4_SdpAtom : : Create ( debug , stream ) ; break ; case
             // AP4_ATOM_TYPE_IKMS : if ( namelen ) return
             // AP4_ERROR_INVALID_FORMAT ; atom = AP4_IkmsAtom : : Create (
             // debug , stream ) ; break ; case AP4_ATOM_TYPE_ISFM : if (
             // namelen ) return AP4_ERROR_INVALID_FORMAT ; atom = AP4_IsfmAtom
             // : : Create ( debug , stream ) ; break ; case AP4_ATOM_TYPE_ISLT
             // : if ( namelen ) return AP4_ERROR_INVALID_FORMAT ; atom =
             // AP4_IsltAtom : : Create ( debug , stream ) ; break ; case
             // AP4_ATOM_TYPE_ODHE : if ( namelen ) return
             // AP4_ERROR_INVALID_FORMAT ; atom = AP4_OdheAtom : : Create (
             // debug , stream , * this ) ; break ; case AP4_ATOM_TYPE_OHDR : if
             // ( namelen ) return AP4_ERROR_INVALID_FORMAT ; atom =
             // AP4_OhdrAtom : : Create ( debug , stream , * this ) ; break ;
             // case AP4_ATOM_TYPE_ODDA : atom = AP4_OddaAtom : : Create (
             // size_64 , stream ) ; break ; case AP4_ATOM_TYPE_ODAF : if (
             // namelen ) return AP4_ERROR_INVALID_FORMAT ; atom = AP4_OdafAtom
             // : : Create ( debug , stream ) ; break ; case AP4_ATOM_TYPE_GRPI
             // : if ( namelen ) return AP4_ERROR_INVALID_FORMAT ; atom =
             // AP4_GrpiAtom : : Create ( debug , stream ) ; break ; case
             // AP4_ATOM_TYPE_IPRO : if ( namelen ) return
             // AP4_ERROR_INVALID_FORMAT ; atom = AP4_IproAtom : : Create (
             // debug , stream , * this ) ; break ; case AP4_ATOM_TYPE_RTP_ : if
             // ( namelen ) return AP4_ERROR_INVALID_FORMAT ; atom = AP4_RtpAtom
             // : : Create ( debug , stream ) ; break ; case AP4_ATOM_TYPE_TFDT
             // : if ( namelen ) return AP4_ERROR_INVALID_FORMAT ; atom =
             // AP4_TfdtAtom : : Create ( debug , stream ) ; break ; case
             // AP4_ATOM_TYPE_TENC : if ( namelen ) return
             // AP4_ERROR_INVALID_FORMAT ; atom = AP4_TencAtom : : Create (
             // debug , stream ) ; break ; case AP4_ATOM_TYPE_SENC : if (
             // namelen ) return AP4_ERROR_INVALID_FORMAT ; atom = AP4_SencAtom
             // : : Create ( debug , stream ) ; break ; case AP4_ATOM_TYPE_SAIZ
             // : if ( namelen ) return AP4_ERROR_INVALID_FORMAT ; atom =
             // AP4_SaizAtom : : Create ( debug , stream ) ; break ; case
             // AP4_ATOM_TYPE_SAIO : if ( namelen ) return
             // AP4_ERROR_INVALID_FORMAT ; atom = AP4_SaioAtom : : Create (
             // debug , stream ) ; break ; case AP4_ATOM_TYPE_PDIN : if (
             // namelen ) return AP4_ERROR_INVALID_FORMAT ; atom = AP4_PdinAtom
             // : : Create ( debug , stream ) ; break ; case AP4_ATOM_TYPE_BLOC
             // : if ( namelen ) return AP4_ERROR_INVALID_FORMAT ; atom =
             // AP4_BlocAtom : : Create ( debug , stream ) ; break ; case
             // AP4_ATOM_TYPE_AINF : if ( namelen ) return
             // AP4_ERROR_INVALID_FORMAT ; atom = AP4_AinfAtom : : Create (
             // debug , stream ) ; break ; case AP4_ATOM_TYPE_PSSH : if (
             // namelen ) return AP4_ERROR_INVALID_FORMAT ; atom = AP4_PsshAtom
             // : : Create ( debug , stream ) ; break ; case AP4_ATOM_TYPE_SIDX
             // : if ( namelen ) return AP4_ERROR_INVALID_FORMAT ; atom =
             // AP4_SidxAtom : : Create ( debug , stream ) ; break ; case
             // AP4_ATOM_TYPE_SBGP : if ( namelen ) return
             // AP4_ERROR_INVALID_FORMAT ; atom = AP4_SbgpAtom : : Create (
             // debug , stream ) ; break ; case AP4_ATOM_TYPE_SGPD : if (
             // namelen ) return AP4_ERROR_INVALID_FORMAT ; atom = AP4_SgpdAtom
             // : : Create ( debug , stream ) ; break ; case AP4_ATOM_TYPE_MKID
             // : if ( namelen ) return AP4_ERROR_INVALID_FORMAT ; if (
             // GetContext ( ) == AP4_ATOM_TYPE_MARL ) { atom = AP4_MkidAtom : :
             // Create ( debug , stream ) ; } break ; case AP4_ATOM_TYPE_DEC3 :
             // if ( namelen ) return AP4_ERROR_INVALID_FORMAT ; if ( GetContext
             // ( ) == AP4_ATOM_TYPE_EC_3 || GetContext ( ) ==
             // AP4_ATOM_TYPE_ENCA ) { atom = AP4_Dec3Atom : : Create ( debug ,
             // stream ) ; } break ; // track ref types case AP4_ATOM_TYPE_HINT
             // : case AP4_ATOM_TYPE_CDSC : case AP4_ATOM_TYPE_SYNC : case
             // AP4_ATOM_TYPE_MPOD : case AP4_ATOM_TYPE_DPND : case
             // AP4_ATOM_TYPE_IPIR : case AP4_ATOM_TYPE_ALIS : case
             // AP4_ATOM_TYPE_CHAP : if ( GetContext ( ) == AP4_ATOM_TYPE_TREF )
             // { if ( namelen ) return AP4_ERROR_INVALID_FORMAT ; atom =
             // AP4_TrefTypeAtom : : Create ( den , debug , stream ) ; } break ;
             // #endif // AP4_CONFIG_MINI_BUILD // container atoms case
             // AP4_ATOM_TYPE_MOOF : case AP4_ATOM_TYPE_MVEX : case
             // AP4_ATOM_TYPE_TRAF : case AP4_ATOM_TYPE_TREF : case
             // AP4_ATOM_TYPE_MFRA : case AP4_ATOM_TYPE_HNTI : case
             // AP4_ATOM_TYPE_STBL : case AP4_ATOM_TYPE_MDIA : case
             // AP4_ATOM_TYPE_DINF : case AP4_ATOM_TYPE_MINF : case
             // AP4_ATOM_TYPE_SCHI : case AP4_ATOM_TYPE_SINF : case
             // AP4_ATOM_TYPE_UDTA : case AP4_ATOM_TYPE_ILST : case
             // AP4_ATOM_TYPE_EDTS : case AP4_ATOM_TYPE_MDRI : case
             // AP4_ATOM_TYPE_WAVE : if ( namelen ) return
             // AP4_ERROR_INVALID_FORMAT ; atom = AP4_ContainerAtom : : Create (
             // den , size_64 , false , force_64 , stream , * this ) ; break ;
             // // containers, only at the top case AP4_ATOM_TYPE_MARL : if (
             // GetContext ( ) == 0 ) { atom = AP4_ContainerAtom : : Create (
             // den , size_64 , false , force_64 , stream , * this ) ; } break ;
             // // full container atoms case AP4_ATOM_TYPE_META : case
             // AP4_ATOM_TYPE_ODRM : case AP4_ATOM_TYPE_ODKM : atom =
             // AP4_ContainerAtom : : Create ( den , size_64 , true , force_64 ,
             // stream , * this ) ; break ; case AP4_ATOM_TYPE_FREE : case
             // AP4_ATOM_TYPE_WIDE : case AP4_ATOM_TYPE_MDAT : // generic atoms
             // break ; default : { // try all the external type handlers
             // AP4_List < TypeHandler > : : Item * dest = m_TypeHandlers .
             // FirstItem ( ) ; while ( dest ) { TypeHandler * handler = dest ->
             // GetData ( ) ; if ( AP4_SUCCEEDED ( handler -> CreateAtom ( den ,
             // debug , stream , GetContext ( ) , atom ) ) ) { break ; } dest =
             // dest -> GetNext ( ) ; } break ; } } } return AP4_SUCCESS ; }