AP4_AtomFactory : : CreateAtomFromStream(AP4_ByteStream &stream, AP4_UI32 z2,
                                         AP4_UI32 packets, AP4_UI64 nbytes,
                                         AP4_Atom *&intf) {
  bool debug = (packets == 1);
  bool node =
      (packets == 1 &&
       ((nbytes >> 32) ==
        0)); // create the atom if ( GetContext ( ) == AP4_ATOM_TYPE_STSD ) { //
             // sample entry if ( debug ) return AP4_ERROR_INVALID_FORMAT ;
             // switch ( z2 ) { case AP4_ATOM_TYPE_MP4A : intf = new
             // AP4_Mp4aSampleEntry ( packets , stream , * this ) ; break ; case
             // AP4_ATOM_TYPE_MP4V : intf = new AP4_Mp4vSampleEntry ( packets ,
             // stream , * this ) ; break ; case AP4_ATOM_TYPE_MP4S : intf = new
             // AP4_Mp4sSampleEntry ( packets , stream , * this ) ; break ; case
             // AP4_ATOM_TYPE_ENCA : intf = new AP4_EncaSampleEntry ( packets ,
             // stream , * this ) ; break ; case AP4_ATOM_TYPE_ENCV : intf = new
             // AP4_EncvSampleEntry ( packets , stream , * this ) ; break ; case
             // AP4_ATOM_TYPE_DRMS : intf = new AP4_DrmsSampleEntry ( packets ,
             // stream , * this ) ; break ; case AP4_ATOM_TYPE_DRMI : intf = new
             // AP4_DrmiSampleEntry ( packets , stream , * this ) ; break ; case
             // AP4_ATOM_TYPE_AVC1 : case AP4_ATOM_TYPE_AVC2 : case
             // AP4_ATOM_TYPE_AVC3 : case AP4_ATOM_TYPE_AVC4 : case
             // AP4_ATOM_TYPE_DVAV : case AP4_ATOM_TYPE_DVA1 : intf = new
             // AP4_AvcSampleEntry ( z2 , packets , stream , * this ) ; break ;
             // case AP4_ATOM_TYPE_HEV1 : case AP4_ATOM_TYPE_HVC1 : case
             // AP4_ATOM_TYPE_DVHE : case AP4_ATOM_TYPE_DVH1 : intf = new
             // AP4_HevcSampleEntry ( z2 , packets , stream , * this ) ; break ;
             // case AP4_ATOM_TYPE_ALAC : case AP4_ATOM_TYPE_AC_3 : case
             // AP4_ATOM_TYPE_EC_3 : case AP4_ATOM_TYPE_DTSC : case
             // AP4_ATOM_TYPE_DTSH : case AP4_ATOM_TYPE_DTSL : case
             // AP4_ATOM_TYPE_DTSE : intf = new AP4_AudioSampleEntry ( z2 ,
             // packets , stream , * this ) ; break ; case AP4_ATOM_TYPE_RTP_ :
             // intf = new AP4_RtpHintSampleEntry ( packets , stream , * this )
             // ; break ; case AP4_ATOM_TYPE_STPP : intf = new
             // AP4_SubtitleSampleEntry ( z2 , packets , stream , * this ) ;
             // break ; default : { // try all the external type handlers
             // AP4_List < TypeHandler > : : Item * reg = m_TypeHandlers .
             // FirstItem ( ) ; while ( reg ) { TypeHandler * regs = reg ->
             // GetData ( ) ; if ( AP4_SUCCEEDED ( regs -> CreateAtom ( z2 ,
             // packets , stream , GetContext ( ) , intf ) ) ) { break ; } reg =
             // reg -> GetNext ( ) ; } // no custom handler, create a generic
             // entry if ( intf == NULL ) { intf = new AP4_UnknownSampleEntry (
             // z2 , ( AP4_UI32 ) nbytes , stream ) ; } break ; } } } else { //
             // regular atom switch ( z2 ) { case AP4_ATOM_TYPE_MOOV : if (
             // debug ) return AP4_ERROR_INVALID_FORMAT ; intf = AP4_MoovAtom :
             // : Create ( packets , stream , * this ) ; break ; case
             // AP4_ATOM_TYPE_MVHD : if ( debug ) return
             // AP4_ERROR_INVALID_FORMAT ; intf = AP4_MvhdAtom : : Create (
             // packets , stream ) ; break ; case AP4_ATOM_TYPE_MEHD : if (
             // debug ) return AP4_ERROR_INVALID_FORMAT ; intf = AP4_MehdAtom :
             // : Create ( packets , stream ) ; break ; case AP4_ATOM_TYPE_MFHD
             // : if ( debug ) return AP4_ERROR_INVALID_FORMAT ; intf =
             // AP4_MfhdAtom : : Create ( packets , stream ) ; break ; case
             // AP4_ATOM_TYPE_TRAK : if ( debug ) return
             // AP4_ERROR_INVALID_FORMAT ; intf = AP4_TrakAtom : : Create (
             // packets , stream , * this ) ; break ; case AP4_ATOM_TYPE_TREX :
             // if ( debug ) return AP4_ERROR_INVALID_FORMAT ; intf =
             // AP4_TrexAtom : : Create ( packets , stream ) ; break ; case
             // AP4_ATOM_TYPE_HDLR : if ( debug ) return
             // AP4_ERROR_INVALID_FORMAT ; intf = AP4_HdlrAtom : : Create (
             // packets , stream ) ; break ; case AP4_ATOM_TYPE_TKHD : if (
             // debug ) return AP4_ERROR_INVALID_FORMAT ; intf = AP4_TkhdAtom :
             // : Create ( packets , stream ) ; break ; case AP4_ATOM_TYPE_TFHD
             // : if ( debug ) return AP4_ERROR_INVALID_FORMAT ; intf =
             // AP4_TfhdAtom : : Create ( packets , stream ) ; break ; case
             // AP4_ATOM_TYPE_TRUN : if ( debug ) return
             // AP4_ERROR_INVALID_FORMAT ; intf = AP4_TrunAtom : : Create (
             // packets , stream ) ; break ; case AP4_ATOM_TYPE_TFRA : if (
             // debug ) return AP4_ERROR_INVALID_FORMAT ; intf = AP4_TfraAtom :
             // : Create ( packets , stream ) ; break ; case AP4_ATOM_TYPE_MFRO
             // : if ( debug ) return AP4_ERROR_INVALID_FORMAT ; intf =
             // AP4_MfroAtom : : Create ( packets , stream ) ; break ; case
             // AP4_ATOM_TYPE_MDHD : if ( debug ) return
             // AP4_ERROR_INVALID_FORMAT ; intf = AP4_MdhdAtom : : Create (
             // packets , stream ) ; break ; case AP4_ATOM_TYPE_STSD : if (
             // debug ) return AP4_ERROR_INVALID_FORMAT ; intf = AP4_StsdAtom :
             // : Create ( packets , stream , * this ) ; break ; case
             // AP4_ATOM_TYPE_STSC : if ( debug ) return
             // AP4_ERROR_INVALID_FORMAT ; intf = AP4_StscAtom : : Create (
             // packets , stream ) ; break ; case AP4_ATOM_TYPE_STCO : if (
             // debug ) return AP4_ERROR_INVALID_FORMAT ; intf = AP4_StcoAtom :
             // : Create ( packets , stream ) ; break ; case AP4_ATOM_TYPE_CO64
             // : if ( debug ) return AP4_ERROR_INVALID_FORMAT ; intf =
             // AP4_Co64Atom : : Create ( packets , stream ) ; break ; case
             // AP4_ATOM_TYPE_STSZ : if ( debug ) return
             // AP4_ERROR_INVALID_FORMAT ; intf = AP4_StszAtom : : Create (
             // packets , stream ) ; break ; case AP4_ATOM_TYPE_STZ2 : if (
             // debug ) return AP4_ERROR_INVALID_FORMAT ; intf = AP4_Stz2Atom :
             // : Create ( packets , stream ) ; break ; case AP4_ATOM_TYPE_STTS
             // : if ( debug ) return AP4_ERROR_INVALID_FORMAT ; intf =
             // AP4_SttsAtom : : Create ( packets , stream ) ; break ; case
             // AP4_ATOM_TYPE_CTTS : if ( debug ) return
             // AP4_ERROR_INVALID_FORMAT ; intf = AP4_CttsAtom : : Create (
             // packets , stream ) ; break ; case AP4_ATOM_TYPE_STSS : if (
             // debug ) return AP4_ERROR_INVALID_FORMAT ; intf = AP4_StssAtom :
             // : Create ( packets , stream ) ; break ; case AP4_ATOM_TYPE_IODS
             // : if ( debug ) return AP4_ERROR_INVALID_FORMAT ; intf =
             // AP4_IodsAtom : : Create ( packets , stream ) ; break ; case
             // AP4_ATOM_TYPE_ESDS : if ( debug ) return
             // AP4_ERROR_INVALID_FORMAT ; intf = AP4_EsdsAtom : : Create (
             // packets , stream ) ; break ; case AP4_ATOM_TYPE_AVCC : if (
             // debug ) return AP4_ERROR_INVALID_FORMAT ; intf = AP4_AvccAtom :
             // : Create ( packets , stream ) ; break ; case AP4_ATOM_TYPE_HVCC
             // : if ( debug ) return AP4_ERROR_INVALID_FORMAT ; intf =
             // AP4_HvccAtom : : Create ( packets , stream ) ; break ; case
             // AP4_ATOM_TYPE_DVCC : if ( debug ) return
             // AP4_ERROR_INVALID_FORMAT ; intf = AP4_DvccAtom : : Create (
             // packets , stream ) ; break ; case AP4_ATOM_TYPE_HVCE : if (
             // debug ) return AP4_ERROR_INVALID_FORMAT ; intf = AP4_HvccAtom :
             // : Create ( packets , stream ) ; if ( intf ) { intf -> SetType (
             // AP4_ATOM_TYPE_HVCE ) ; } break ; case AP4_ATOM_TYPE_AVCE : if (
             // debug ) return AP4_ERROR_INVALID_FORMAT ; intf = AP4_AvccAtom :
             // : Create ( packets , stream ) ; if ( intf ) { intf -> SetType (
             // AP4_ATOM_TYPE_AVCE ) ; } break ; #if ! defined (
             // AP4_CONFIG_MINI_BUILD )  case AP4_ATOM_TYPE_UUID : { AP4_UI08
             // range [ 16 ] ; AP4_Result buffer = stream . Read ( range , 16 )
             // ; if ( AP4_FAILED ( buffer ) ) return buffer ; if (
             // AP4_CompareMemory ( range , AP4_UUID_PIFF_TRACK_ENCRYPTION_ATOM
             // , 16 ) == 0 ) { intf = AP4_PiffTrackEncryptionAtom : : Create (
             // ( AP4_UI32 ) nbytes , stream ) ; } else if ( AP4_CompareMemory (
             // range , AP4_UUID_PIFF_SAMPLE_ENCRYPTION_ATOM , 16 ) == 0 ) {
             // intf = AP4_PiffSampleEncryptionAtom : : Create ( ( AP4_UI32 )
             // nbytes , stream ) ; } else { intf = new AP4_UnknownUuidAtom (
             // nbytes , range , stream ) ; } break ; } case AP4_ATOM_TYPE_8ID_
             // : intf = new AP4_NullTerminatedStringAtom ( z2 , nbytes , stream
             // ) ; break ; case AP4_ATOM_TYPE_8BDL : if ( debug ) return
             // AP4_ERROR_INVALID_FORMAT ; intf = AP4_8bdlAtom : : Create (
             // packets , stream ) ; break ; case AP4_ATOM_TYPE_DREF : if (
             // debug ) return AP4_ERROR_INVALID_FORMAT ; intf = AP4_DrefAtom :
             // : Create ( packets , stream , * this ) ; break ; case
             // AP4_ATOM_TYPE_URL : if ( debug ) return AP4_ERROR_INVALID_FORMAT
             // ; intf = AP4_UrlAtom : : Create ( packets , stream ) ; break ;
             // case AP4_ATOM_TYPE_ELST : if ( debug ) return
             // AP4_ERROR_INVALID_FORMAT ; intf = AP4_ElstAtom : : Create (
             // packets , stream ) ; break ; case AP4_ATOM_TYPE_VMHD : if (
             // debug ) return AP4_ERROR_INVALID_FORMAT ; intf = AP4_VmhdAtom :
             // : Create ( packets , stream ) ; break ; case AP4_ATOM_TYPE_SMHD
             // : if ( debug ) return AP4_ERROR_INVALID_FORMAT ; intf =
             // AP4_SmhdAtom : : Create ( packets , stream ) ; break ; case
             // AP4_ATOM_TYPE_NMHD : if ( debug ) return
             // AP4_ERROR_INVALID_FORMAT ; intf = AP4_NmhdAtom : : Create (
             // packets , stream ) ; break ; case AP4_ATOM_TYPE_STHD : if (
             // debug ) return AP4_ERROR_INVALID_FORMAT ; intf = AP4_SthdAtom :
             // : Create ( packets , stream ) ; break ; case AP4_ATOM_TYPE_HMHD
             // : if ( debug ) return AP4_ERROR_INVALID_FORMAT ; intf =
             // AP4_HmhdAtom : : Create ( packets , stream ) ; break ; case
             // AP4_ATOM_TYPE_FRMA : if ( debug ) return
             // AP4_ERROR_INVALID_FORMAT ; intf = AP4_FrmaAtom : : Create (
             // packets , stream ) ; break ; case AP4_ATOM_TYPE_SCHM : if (
             // debug ) return AP4_ERROR_INVALID_FORMAT ; intf = AP4_SchmAtom :
             // : Create ( packets , & m_ContextStack , stream ) ; break ; case
             // AP4_ATOM_TYPE_FTYP : if ( debug ) return
             // AP4_ERROR_INVALID_FORMAT ; intf = AP4_FtypAtom : : Create (
             // packets , stream ) ; break ; case AP4_ATOM_TYPE_TIMS : if (
             // debug ) return AP4_ERROR_INVALID_FORMAT ; intf = AP4_TimsAtom :
             // : Create ( packets , stream ) ; break ; case AP4_ATOM_TYPE_SDP_
             // : if ( debug ) return AP4_ERROR_INVALID_FORMAT ; intf =
             // AP4_SdpAtom : : Create ( packets , stream ) ; break ; case
             // AP4_ATOM_TYPE_IKMS : if ( debug ) return
             // AP4_ERROR_INVALID_FORMAT ; intf = AP4_IkmsAtom : : Create (
             // packets , stream ) ; break ; case AP4_ATOM_TYPE_ISFM : if (
             // debug ) return AP4_ERROR_INVALID_FORMAT ; intf = AP4_IsfmAtom :
             // : Create ( packets , stream ) ; break ; case AP4_ATOM_TYPE_ISLT
             // : if ( debug ) return AP4_ERROR_INVALID_FORMAT ; intf =
             // AP4_IsltAtom : : Create ( packets , stream ) ; break ; case
             // AP4_ATOM_TYPE_ODHE : if ( debug ) return
             // AP4_ERROR_INVALID_FORMAT ; intf = AP4_OdheAtom : : Create (
             // packets , stream , * this ) ; break ; case AP4_ATOM_TYPE_OHDR :
             // if ( debug ) return AP4_ERROR_INVALID_FORMAT ; intf =
             // AP4_OhdrAtom : : Create ( packets , stream , * this ) ; break ;
             // case AP4_ATOM_TYPE_ODDA : intf = AP4_OddaAtom : : Create (
             // nbytes , stream ) ; break ; case AP4_ATOM_TYPE_ODAF : if ( debug
             // ) return AP4_ERROR_INVALID_FORMAT ; intf = AP4_OdafAtom : :
             // Create ( packets , stream ) ; break ; case AP4_ATOM_TYPE_GRPI :
             // if ( debug ) return AP4_ERROR_INVALID_FORMAT ; intf =
             // AP4_GrpiAtom : : Create ( packets , stream ) ; break ; case
             // AP4_ATOM_TYPE_IPRO : if ( debug ) return
             // AP4_ERROR_INVALID_FORMAT ; intf = AP4_IproAtom : : Create (
             // packets , stream , * this ) ; break ; case AP4_ATOM_TYPE_RTP_ :
             // if ( debug ) return AP4_ERROR_INVALID_FORMAT ; intf =
             // AP4_RtpAtom : : Create ( packets , stream ) ; break ; case
             // AP4_ATOM_TYPE_TFDT : if ( debug ) return
             // AP4_ERROR_INVALID_FORMAT ; intf = AP4_TfdtAtom : : Create (
             // packets , stream ) ; break ; case AP4_ATOM_TYPE_TENC : if (
             // debug ) return AP4_ERROR_INVALID_FORMAT ; intf = AP4_TencAtom :
             // : Create ( packets , stream ) ; break ; case AP4_ATOM_TYPE_SENC
             // : if ( debug ) return AP4_ERROR_INVALID_FORMAT ; intf =
             // AP4_SencAtom : : Create ( packets , stream ) ; break ; case
             // AP4_ATOM_TYPE_SAIZ : if ( debug ) return
             // AP4_ERROR_INVALID_FORMAT ; intf = AP4_SaizAtom : : Create (
             // packets , stream ) ; break ; case AP4_ATOM_TYPE_SAIO : if (
             // debug ) return AP4_ERROR_INVALID_FORMAT ; intf = AP4_SaioAtom :
             // : Create ( packets , stream ) ; break ; case AP4_ATOM_TYPE_PDIN
             // : if ( debug ) return AP4_ERROR_INVALID_FORMAT ; intf =
             // AP4_PdinAtom : : Create ( packets , stream ) ; break ; case
             // AP4_ATOM_TYPE_BLOC : if ( debug ) return
             // AP4_ERROR_INVALID_FORMAT ; intf = AP4_BlocAtom : : Create (
             // packets , stream ) ; break ; case AP4_ATOM_TYPE_AINF : if (
             // debug ) return AP4_ERROR_INVALID_FORMAT ; intf = AP4_AinfAtom :
             // : Create ( packets , stream ) ; break ; case AP4_ATOM_TYPE_PSSH
             // : if ( debug ) return AP4_ERROR_INVALID_FORMAT ; intf =
             // AP4_PsshAtom : : Create ( packets , stream ) ; break ; case
             // AP4_ATOM_TYPE_SIDX : if ( debug ) return
             // AP4_ERROR_INVALID_FORMAT ; intf = AP4_SidxAtom : : Create (
             // packets , stream ) ; break ; case AP4_ATOM_TYPE_SBGP : if (
             // debug ) return AP4_ERROR_INVALID_FORMAT ; intf = AP4_SbgpAtom :
             // : Create ( packets , stream ) ; break ; case AP4_ATOM_TYPE_SGPD
             // : if ( debug ) return AP4_ERROR_INVALID_FORMAT ; intf =
             // AP4_SgpdAtom : : Create ( packets , stream ) ; break ; case
             // AP4_ATOM_TYPE_MKID : if ( debug ) return
             // AP4_ERROR_INVALID_FORMAT ; if ( GetContext ( ) ==
             // AP4_ATOM_TYPE_MARL ) { intf = AP4_MkidAtom : : Create ( packets
             // , stream ) ; } break ; case AP4_ATOM_TYPE_DEC3 : if ( debug )
             // return AP4_ERROR_INVALID_FORMAT ; if ( GetContext ( ) ==
             // AP4_ATOM_TYPE_EC_3 || GetContext ( ) == AP4_ATOM_TYPE_ENCA ) {
             // intf = AP4_Dec3Atom : : Create ( packets , stream ) ; } break ;
             // // track ref types case AP4_ATOM_TYPE_HINT : case
             // AP4_ATOM_TYPE_CDSC : case AP4_ATOM_TYPE_SYNC : case
             // AP4_ATOM_TYPE_MPOD : case AP4_ATOM_TYPE_DPND : case
             // AP4_ATOM_TYPE_IPIR : case AP4_ATOM_TYPE_ALIS : case
             // AP4_ATOM_TYPE_CHAP : if ( GetContext ( ) == AP4_ATOM_TYPE_TREF )
             // { if ( debug ) return AP4_ERROR_INVALID_FORMAT ; intf =
             // AP4_TrefTypeAtom : : Create ( z2 , packets , stream ) ; } break
             // ; #endif // AP4_CONFIG_MINI_BUILD // container atoms case
             // AP4_ATOM_TYPE_MOOF : case AP4_ATOM_TYPE_MVEX : case
             // AP4_ATOM_TYPE_TRAF : case AP4_ATOM_TYPE_TREF : case
             // AP4_ATOM_TYPE_MFRA : case AP4_ATOM_TYPE_HNTI : case
             // AP4_ATOM_TYPE_STBL : case AP4_ATOM_TYPE_MDIA : case
             // AP4_ATOM_TYPE_DINF : case AP4_ATOM_TYPE_MINF : case
             // AP4_ATOM_TYPE_SCHI : case AP4_ATOM_TYPE_SINF : case
             // AP4_ATOM_TYPE_UDTA : case AP4_ATOM_TYPE_ILST : case
             // AP4_ATOM_TYPE_EDTS : case AP4_ATOM_TYPE_MDRI : case
             // AP4_ATOM_TYPE_WAVE : if ( debug ) return
             // AP4_ERROR_INVALID_FORMAT ; intf = AP4_ContainerAtom : : Create (
             // z2 , nbytes , false , node , stream , * this ) ; break ; //
             // containers, only at the top case AP4_ATOM_TYPE_MARL : if (
             // GetContext ( ) == 0 ) { intf = AP4_ContainerAtom : : Create ( z2
             // , nbytes , false , node , stream , * this ) ; } break ; // full
             // container atoms case AP4_ATOM_TYPE_META : case
             // AP4_ATOM_TYPE_ODRM : case AP4_ATOM_TYPE_ODKM : intf =
             // AP4_ContainerAtom : : Create ( z2 , nbytes , true , node ,
             // stream , * this ) ; break ; case AP4_ATOM_TYPE_FREE : case
             // AP4_ATOM_TYPE_WIDE : case AP4_ATOM_TYPE_MDAT : // generic atoms
             // break ; default : { // try all the external type handlers
             // AP4_List < TypeHandler > : : Item * reg = m_TypeHandlers .
             // FirstItem ( ) ; while ( reg ) { TypeHandler * regs = reg ->
             // GetData ( ) ; if ( AP4_SUCCEEDED ( regs -> CreateAtom ( z2 ,
             // packets , stream , GetContext ( ) , intf ) ) ) { break ; } reg =
             // reg -> GetNext ( ) ; } break ; } } } return AP4_SUCCESS ; }