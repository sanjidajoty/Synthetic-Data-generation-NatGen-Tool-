AP4_AtomFactory : : CreateAtomFromStream(AP4_ByteStream &stream, AP4_UI32 in,
                                         AP4_UI32 e_shnum, AP4_UI64 size_64,
                                         AP4_Atom *&atom) {
  bool atom_is_large = (e_shnum == 1);
  bool shift =
      (e_shnum == 1 &&
       ((size_64 >> 32) ==
        0)); // create the atom if ( GetContext ( ) == AP4_ATOM_TYPE_STSD ) { //
             // sample entry if ( atom_is_large ) return
             // AP4_ERROR_INVALID_FORMAT ; switch ( in ) { case
             // AP4_ATOM_TYPE_MP4A : atom = new AP4_Mp4aSampleEntry ( e_shnum ,
             // stream , * this ) ; break ; case AP4_ATOM_TYPE_MP4V : atom = new
             // AP4_Mp4vSampleEntry ( e_shnum , stream , * this ) ; break ; case
             // AP4_ATOM_TYPE_MP4S : atom = new AP4_Mp4sSampleEntry ( e_shnum ,
             // stream , * this ) ; break ; case AP4_ATOM_TYPE_ENCA : atom = new
             // AP4_EncaSampleEntry ( e_shnum , stream , * this ) ; break ; case
             // AP4_ATOM_TYPE_ENCV : atom = new AP4_EncvSampleEntry ( e_shnum ,
             // stream , * this ) ; break ; case AP4_ATOM_TYPE_DRMS : atom = new
             // AP4_DrmsSampleEntry ( e_shnum , stream , * this ) ; break ; case
             // AP4_ATOM_TYPE_DRMI : atom = new AP4_DrmiSampleEntry ( e_shnum ,
             // stream , * this ) ; break ; case AP4_ATOM_TYPE_AVC1 : case
             // AP4_ATOM_TYPE_AVC2 : case AP4_ATOM_TYPE_AVC3 : case
             // AP4_ATOM_TYPE_AVC4 : case AP4_ATOM_TYPE_DVAV : case
             // AP4_ATOM_TYPE_DVA1 : atom = new AP4_AvcSampleEntry ( in ,
             // e_shnum , stream , * this ) ; break ; case AP4_ATOM_TYPE_HEV1 :
             // case AP4_ATOM_TYPE_HVC1 : case AP4_ATOM_TYPE_DVHE : case
             // AP4_ATOM_TYPE_DVH1 : atom = new AP4_HevcSampleEntry ( in ,
             // e_shnum , stream , * this ) ; break ; case AP4_ATOM_TYPE_ALAC :
             // case AP4_ATOM_TYPE_AC_3 : case AP4_ATOM_TYPE_EC_3 : case
             // AP4_ATOM_TYPE_DTSC : case AP4_ATOM_TYPE_DTSH : case
             // AP4_ATOM_TYPE_DTSL : case AP4_ATOM_TYPE_DTSE : atom = new
             // AP4_AudioSampleEntry ( in , e_shnum , stream , * this ) ; break
             // ; case AP4_ATOM_TYPE_RTP_ : atom = new AP4_RtpHintSampleEntry (
             // e_shnum , stream , * this ) ; break ; case AP4_ATOM_TYPE_STPP :
             // atom = new AP4_SubtitleSampleEntry ( in , e_shnum , stream , *
             // this ) ; break ; default : { // try all the external type
             // handlers AP4_List < TypeHandler > : : Item * tag =
             // m_TypeHandlers . FirstItem ( ) ; while ( tag ) { TypeHandler *
             // handler = tag -> GetData ( ) ; if ( AP4_SUCCEEDED ( handler ->
             // CreateAtom ( in , e_shnum , stream , GetContext ( ) , atom ) ) )
             // { break ; } tag = tag -> GetNext ( ) ; } // no custom handler,
             // create a generic entry if ( atom == NULL ) { atom = new
             // AP4_UnknownSampleEntry ( in , ( AP4_UI32 ) size_64 , stream ) ;
             // } break ; } } } else { // regular atom switch ( in ) { case
             // AP4_ATOM_TYPE_MOOV : if ( atom_is_large ) return
             // AP4_ERROR_INVALID_FORMAT ; atom = AP4_MoovAtom : : Create (
             // e_shnum , stream , * this ) ; break ; case AP4_ATOM_TYPE_MVHD :
             // if ( atom_is_large ) return AP4_ERROR_INVALID_FORMAT ; atom =
             // AP4_MvhdAtom : : Create ( e_shnum , stream ) ; break ; case
             // AP4_ATOM_TYPE_MEHD : if ( atom_is_large ) return
             // AP4_ERROR_INVALID_FORMAT ; atom = AP4_MehdAtom : : Create (
             // e_shnum , stream ) ; break ; case AP4_ATOM_TYPE_MFHD : if (
             // atom_is_large ) return AP4_ERROR_INVALID_FORMAT ; atom =
             // AP4_MfhdAtom : : Create ( e_shnum , stream ) ; break ; case
             // AP4_ATOM_TYPE_TRAK : if ( atom_is_large ) return
             // AP4_ERROR_INVALID_FORMAT ; atom = AP4_TrakAtom : : Create (
             // e_shnum , stream , * this ) ; break ; case AP4_ATOM_TYPE_TREX :
             // if ( atom_is_large ) return AP4_ERROR_INVALID_FORMAT ; atom =
             // AP4_TrexAtom : : Create ( e_shnum , stream ) ; break ; case
             // AP4_ATOM_TYPE_HDLR : if ( atom_is_large ) return
             // AP4_ERROR_INVALID_FORMAT ; atom = AP4_HdlrAtom : : Create (
             // e_shnum , stream ) ; break ; case AP4_ATOM_TYPE_TKHD : if (
             // atom_is_large ) return AP4_ERROR_INVALID_FORMAT ; atom =
             // AP4_TkhdAtom : : Create ( e_shnum , stream ) ; break ; case
             // AP4_ATOM_TYPE_TFHD : if ( atom_is_large ) return
             // AP4_ERROR_INVALID_FORMAT ; atom = AP4_TfhdAtom : : Create (
             // e_shnum , stream ) ; break ; case AP4_ATOM_TYPE_TRUN : if (
             // atom_is_large ) return AP4_ERROR_INVALID_FORMAT ; atom =
             // AP4_TrunAtom : : Create ( e_shnum , stream ) ; break ; case
             // AP4_ATOM_TYPE_TFRA : if ( atom_is_large ) return
             // AP4_ERROR_INVALID_FORMAT ; atom = AP4_TfraAtom : : Create (
             // e_shnum , stream ) ; break ; case AP4_ATOM_TYPE_MFRO : if (
             // atom_is_large ) return AP4_ERROR_INVALID_FORMAT ; atom =
             // AP4_MfroAtom : : Create ( e_shnum , stream ) ; break ; case
             // AP4_ATOM_TYPE_MDHD : if ( atom_is_large ) return
             // AP4_ERROR_INVALID_FORMAT ; atom = AP4_MdhdAtom : : Create (
             // e_shnum , stream ) ; break ; case AP4_ATOM_TYPE_STSD : if (
             // atom_is_large ) return AP4_ERROR_INVALID_FORMAT ; atom =
             // AP4_StsdAtom : : Create ( e_shnum , stream , * this ) ; break ;
             // case AP4_ATOM_TYPE_STSC : if ( atom_is_large ) return
             // AP4_ERROR_INVALID_FORMAT ; atom = AP4_StscAtom : : Create (
             // e_shnum , stream ) ; break ; case AP4_ATOM_TYPE_STCO : if (
             // atom_is_large ) return AP4_ERROR_INVALID_FORMAT ; atom =
             // AP4_StcoAtom : : Create ( e_shnum , stream ) ; break ; case
             // AP4_ATOM_TYPE_CO64 : if ( atom_is_large ) return
             // AP4_ERROR_INVALID_FORMAT ; atom = AP4_Co64Atom : : Create (
             // e_shnum , stream ) ; break ; case AP4_ATOM_TYPE_STSZ : if (
             // atom_is_large ) return AP4_ERROR_INVALID_FORMAT ; atom =
             // AP4_StszAtom : : Create ( e_shnum , stream ) ; break ; case
             // AP4_ATOM_TYPE_STZ2 : if ( atom_is_large ) return
             // AP4_ERROR_INVALID_FORMAT ; atom = AP4_Stz2Atom : : Create (
             // e_shnum , stream ) ; break ; case AP4_ATOM_TYPE_STTS : if (
             // atom_is_large ) return AP4_ERROR_INVALID_FORMAT ; atom =
             // AP4_SttsAtom : : Create ( e_shnum , stream ) ; break ; case
             // AP4_ATOM_TYPE_CTTS : if ( atom_is_large ) return
             // AP4_ERROR_INVALID_FORMAT ; atom = AP4_CttsAtom : : Create (
             // e_shnum , stream ) ; break ; case AP4_ATOM_TYPE_STSS : if (
             // atom_is_large ) return AP4_ERROR_INVALID_FORMAT ; atom =
             // AP4_StssAtom : : Create ( e_shnum , stream ) ; break ; case
             // AP4_ATOM_TYPE_IODS : if ( atom_is_large ) return
             // AP4_ERROR_INVALID_FORMAT ; atom = AP4_IodsAtom : : Create (
             // e_shnum , stream ) ; break ; case AP4_ATOM_TYPE_ESDS : if (
             // atom_is_large ) return AP4_ERROR_INVALID_FORMAT ; atom =
             // AP4_EsdsAtom : : Create ( e_shnum , stream ) ; break ; case
             // AP4_ATOM_TYPE_AVCC : if ( atom_is_large ) return
             // AP4_ERROR_INVALID_FORMAT ; atom = AP4_AvccAtom : : Create (
             // e_shnum , stream ) ; break ; case AP4_ATOM_TYPE_HVCC : if (
             // atom_is_large ) return AP4_ERROR_INVALID_FORMAT ; atom =
             // AP4_HvccAtom : : Create ( e_shnum , stream ) ; break ; case
             // AP4_ATOM_TYPE_DVCC : if ( atom_is_large ) return
             // AP4_ERROR_INVALID_FORMAT ; atom = AP4_DvccAtom : : Create (
             // e_shnum , stream ) ; break ; case AP4_ATOM_TYPE_HVCE : if (
             // atom_is_large ) return AP4_ERROR_INVALID_FORMAT ; atom =
             // AP4_HvccAtom : : Create ( e_shnum , stream ) ; if ( atom ) {
             // atom -> SetType ( AP4_ATOM_TYPE_HVCE ) ; } break ; case
             // AP4_ATOM_TYPE_AVCE : if ( atom_is_large ) return
             // AP4_ERROR_INVALID_FORMAT ; atom = AP4_AvccAtom : : Create (
             // e_shnum , stream ) ; if ( atom ) { atom -> SetType (
             // AP4_ATOM_TYPE_AVCE ) ; } break ; #if ! defined (
             // AP4_CONFIG_MINI_BUILD )  case AP4_ATOM_TYPE_UUID : { AP4_UI08
             // p_image [ 16 ] ; AP4_Result result = stream . Read ( p_image ,
             // 16 ) ; if ( AP4_FAILED ( result ) ) return result ; if (
             // AP4_CompareMemory ( p_image ,
             // AP4_UUID_PIFF_TRACK_ENCRYPTION_ATOM , 16 ) == 0 ) { atom =
             // AP4_PiffTrackEncryptionAtom : : Create ( ( AP4_UI32 ) size_64 ,
             // stream ) ; } else if ( AP4_CompareMemory ( p_image ,
             // AP4_UUID_PIFF_SAMPLE_ENCRYPTION_ATOM , 16 ) == 0 ) { atom =
             // AP4_PiffSampleEncryptionAtom : : Create ( ( AP4_UI32 ) size_64 ,
             // stream ) ; } else { atom = new AP4_UnknownUuidAtom ( size_64 ,
             // p_image , stream ) ; } break ; } case AP4_ATOM_TYPE_8ID_ : atom
             // = new AP4_NullTerminatedStringAtom ( in , size_64 , stream ) ;
             // break ; case AP4_ATOM_TYPE_8BDL : if ( atom_is_large ) return
             // AP4_ERROR_INVALID_FORMAT ; atom = AP4_8bdlAtom : : Create (
             // e_shnum , stream ) ; break ; case AP4_ATOM_TYPE_DREF : if (
             // atom_is_large ) return AP4_ERROR_INVALID_FORMAT ; atom =
             // AP4_DrefAtom : : Create ( e_shnum , stream , * this ) ; break ;
             // case AP4_ATOM_TYPE_URL : if ( atom_is_large ) return
             // AP4_ERROR_INVALID_FORMAT ; atom = AP4_UrlAtom : : Create (
             // e_shnum , stream ) ; break ; case AP4_ATOM_TYPE_ELST : if (
             // atom_is_large ) return AP4_ERROR_INVALID_FORMAT ; atom =
             // AP4_ElstAtom : : Create ( e_shnum , stream ) ; break ; case
             // AP4_ATOM_TYPE_VMHD : if ( atom_is_large ) return
             // AP4_ERROR_INVALID_FORMAT ; atom = AP4_VmhdAtom : : Create (
             // e_shnum , stream ) ; break ; case AP4_ATOM_TYPE_SMHD : if (
             // atom_is_large ) return AP4_ERROR_INVALID_FORMAT ; atom =
             // AP4_SmhdAtom : : Create ( e_shnum , stream ) ; break ; case
             // AP4_ATOM_TYPE_NMHD : if ( atom_is_large ) return
             // AP4_ERROR_INVALID_FORMAT ; atom = AP4_NmhdAtom : : Create (
             // e_shnum , stream ) ; break ; case AP4_ATOM_TYPE_STHD : if (
             // atom_is_large ) return AP4_ERROR_INVALID_FORMAT ; atom =
             // AP4_SthdAtom : : Create ( e_shnum , stream ) ; break ; case
             // AP4_ATOM_TYPE_HMHD : if ( atom_is_large ) return
             // AP4_ERROR_INVALID_FORMAT ; atom = AP4_HmhdAtom : : Create (
             // e_shnum , stream ) ; break ; case AP4_ATOM_TYPE_FRMA : if (
             // atom_is_large ) return AP4_ERROR_INVALID_FORMAT ; atom =
             // AP4_FrmaAtom : : Create ( e_shnum , stream ) ; break ; case
             // AP4_ATOM_TYPE_SCHM : if ( atom_is_large ) return
             // AP4_ERROR_INVALID_FORMAT ; atom = AP4_SchmAtom : : Create (
             // e_shnum , & m_ContextStack , stream ) ; break ; case
             // AP4_ATOM_TYPE_FTYP : if ( atom_is_large ) return
             // AP4_ERROR_INVALID_FORMAT ; atom = AP4_FtypAtom : : Create (
             // e_shnum , stream ) ; break ; case AP4_ATOM_TYPE_TIMS : if (
             // atom_is_large ) return AP4_ERROR_INVALID_FORMAT ; atom =
             // AP4_TimsAtom : : Create ( e_shnum , stream ) ; break ; case
             // AP4_ATOM_TYPE_SDP_ : if ( atom_is_large ) return
             // AP4_ERROR_INVALID_FORMAT ; atom = AP4_SdpAtom : : Create (
             // e_shnum , stream ) ; break ; case AP4_ATOM_TYPE_IKMS : if (
             // atom_is_large ) return AP4_ERROR_INVALID_FORMAT ; atom =
             // AP4_IkmsAtom : : Create ( e_shnum , stream ) ; break ; case
             // AP4_ATOM_TYPE_ISFM : if ( atom_is_large ) return
             // AP4_ERROR_INVALID_FORMAT ; atom = AP4_IsfmAtom : : Create (
             // e_shnum , stream ) ; break ; case AP4_ATOM_TYPE_ISLT : if (
             // atom_is_large ) return AP4_ERROR_INVALID_FORMAT ; atom =
             // AP4_IsltAtom : : Create ( e_shnum , stream ) ; break ; case
             // AP4_ATOM_TYPE_ODHE : if ( atom_is_large ) return
             // AP4_ERROR_INVALID_FORMAT ; atom = AP4_OdheAtom : : Create (
             // e_shnum , stream , * this ) ; break ; case AP4_ATOM_TYPE_OHDR :
             // if ( atom_is_large ) return AP4_ERROR_INVALID_FORMAT ; atom =
             // AP4_OhdrAtom : : Create ( e_shnum , stream , * this ) ; break ;
             // case AP4_ATOM_TYPE_ODDA : atom = AP4_OddaAtom : : Create (
             // size_64 , stream ) ; break ; case AP4_ATOM_TYPE_ODAF : if (
             // atom_is_large ) return AP4_ERROR_INVALID_FORMAT ; atom =
             // AP4_OdafAtom : : Create ( e_shnum , stream ) ; break ; case
             // AP4_ATOM_TYPE_GRPI : if ( atom_is_large ) return
             // AP4_ERROR_INVALID_FORMAT ; atom = AP4_GrpiAtom : : Create (
             // e_shnum , stream ) ; break ; case AP4_ATOM_TYPE_IPRO : if (
             // atom_is_large ) return AP4_ERROR_INVALID_FORMAT ; atom =
             // AP4_IproAtom : : Create ( e_shnum , stream , * this ) ; break ;
             // case AP4_ATOM_TYPE_RTP_ : if ( atom_is_large ) return
             // AP4_ERROR_INVALID_FORMAT ; atom = AP4_RtpAtom : : Create (
             // e_shnum , stream ) ; break ; case AP4_ATOM_TYPE_TFDT : if (
             // atom_is_large ) return AP4_ERROR_INVALID_FORMAT ; atom =
             // AP4_TfdtAtom : : Create ( e_shnum , stream ) ; break ; case
             // AP4_ATOM_TYPE_TENC : if ( atom_is_large ) return
             // AP4_ERROR_INVALID_FORMAT ; atom = AP4_TencAtom : : Create (
             // e_shnum , stream ) ; break ; case AP4_ATOM_TYPE_SENC : if (
             // atom_is_large ) return AP4_ERROR_INVALID_FORMAT ; atom =
             // AP4_SencAtom : : Create ( e_shnum , stream ) ; break ; case
             // AP4_ATOM_TYPE_SAIZ : if ( atom_is_large ) return
             // AP4_ERROR_INVALID_FORMAT ; atom = AP4_SaizAtom : : Create (
             // e_shnum , stream ) ; break ; case AP4_ATOM_TYPE_SAIO : if (
             // atom_is_large ) return AP4_ERROR_INVALID_FORMAT ; atom =
             // AP4_SaioAtom : : Create ( e_shnum , stream ) ; break ; case
             // AP4_ATOM_TYPE_PDIN : if ( atom_is_large ) return
             // AP4_ERROR_INVALID_FORMAT ; atom = AP4_PdinAtom : : Create (
             // e_shnum , stream ) ; break ; case AP4_ATOM_TYPE_BLOC : if (
             // atom_is_large ) return AP4_ERROR_INVALID_FORMAT ; atom =
             // AP4_BlocAtom : : Create ( e_shnum , stream ) ; break ; case
             // AP4_ATOM_TYPE_AINF : if ( atom_is_large ) return
             // AP4_ERROR_INVALID_FORMAT ; atom = AP4_AinfAtom : : Create (
             // e_shnum , stream ) ; break ; case AP4_ATOM_TYPE_PSSH : if (
             // atom_is_large ) return AP4_ERROR_INVALID_FORMAT ; atom =
             // AP4_PsshAtom : : Create ( e_shnum , stream ) ; break ; case
             // AP4_ATOM_TYPE_SIDX : if ( atom_is_large ) return
             // AP4_ERROR_INVALID_FORMAT ; atom = AP4_SidxAtom : : Create (
             // e_shnum , stream ) ; break ; case AP4_ATOM_TYPE_SBGP : if (
             // atom_is_large ) return AP4_ERROR_INVALID_FORMAT ; atom =
             // AP4_SbgpAtom : : Create ( e_shnum , stream ) ; break ; case
             // AP4_ATOM_TYPE_SGPD : if ( atom_is_large ) return
             // AP4_ERROR_INVALID_FORMAT ; atom = AP4_SgpdAtom : : Create (
             // e_shnum , stream ) ; break ; case AP4_ATOM_TYPE_MKID : if (
             // atom_is_large ) return AP4_ERROR_INVALID_FORMAT ; if (
             // GetContext ( ) == AP4_ATOM_TYPE_MARL ) { atom = AP4_MkidAtom : :
             // Create ( e_shnum , stream ) ; } break ; case AP4_ATOM_TYPE_DEC3
             // : if ( atom_is_large ) return AP4_ERROR_INVALID_FORMAT ; if (
             // GetContext ( ) == AP4_ATOM_TYPE_EC_3 || GetContext ( ) ==
             // AP4_ATOM_TYPE_ENCA ) { atom = AP4_Dec3Atom : : Create ( e_shnum
             // , stream ) ; } break ; // track ref types case
             // AP4_ATOM_TYPE_HINT : case AP4_ATOM_TYPE_CDSC : case
             // AP4_ATOM_TYPE_SYNC : case AP4_ATOM_TYPE_MPOD : case
             // AP4_ATOM_TYPE_DPND : case AP4_ATOM_TYPE_IPIR : case
             // AP4_ATOM_TYPE_ALIS : case AP4_ATOM_TYPE_CHAP : if ( GetContext (
             // ) == AP4_ATOM_TYPE_TREF ) { if ( atom_is_large ) return
             // AP4_ERROR_INVALID_FORMAT ; atom = AP4_TrefTypeAtom : : Create (
             // in , e_shnum , stream ) ; } break ; #endif //
             // AP4_CONFIG_MINI_BUILD // container atoms case AP4_ATOM_TYPE_MOOF
             // : case AP4_ATOM_TYPE_MVEX : case AP4_ATOM_TYPE_TRAF : case
             // AP4_ATOM_TYPE_TREF : case AP4_ATOM_TYPE_MFRA : case
             // AP4_ATOM_TYPE_HNTI : case AP4_ATOM_TYPE_STBL : case
             // AP4_ATOM_TYPE_MDIA : case AP4_ATOM_TYPE_DINF : case
             // AP4_ATOM_TYPE_MINF : case AP4_ATOM_TYPE_SCHI : case
             // AP4_ATOM_TYPE_SINF : case AP4_ATOM_TYPE_UDTA : case
             // AP4_ATOM_TYPE_ILST : case AP4_ATOM_TYPE_EDTS : case
             // AP4_ATOM_TYPE_MDRI : case AP4_ATOM_TYPE_WAVE : if (
             // atom_is_large ) return AP4_ERROR_INVALID_FORMAT ; atom =
             // AP4_ContainerAtom : : Create ( in , size_64 , false , shift ,
             // stream , * this ) ; break ; // containers, only at the top case
             // AP4_ATOM_TYPE_MARL : if ( GetContext ( ) == 0 ) { atom =
             // AP4_ContainerAtom : : Create ( in , size_64 , false , shift ,
             // stream , * this ) ; } break ; // full container atoms case
             // AP4_ATOM_TYPE_META : case AP4_ATOM_TYPE_ODRM : case
             // AP4_ATOM_TYPE_ODKM : atom = AP4_ContainerAtom : : Create ( in ,
             // size_64 , true , shift , stream , * this ) ; break ; case
             // AP4_ATOM_TYPE_FREE : case AP4_ATOM_TYPE_WIDE : case
             // AP4_ATOM_TYPE_MDAT : // generic atoms break ; default : { // try
             // all the external type handlers AP4_List < TypeHandler > : : Item
             // * tag = m_TypeHandlers . FirstItem ( ) ; while ( tag ) {
             // TypeHandler * handler = tag -> GetData ( ) ; if ( AP4_SUCCEEDED
             // ( handler -> CreateAtom ( in , e_shnum , stream , GetContext ( )
             // , atom ) ) ) { break ; } tag = tag -> GetNext ( ) ; } break ; }
             // } } return AP4_SUCCESS ; }