AP4_AtomFactory
    : : CreateAtomFromStream(AP4_ByteStream &stream, AP4_UI32 temp, AP4_UI32 y0,
                             AP4_UI64 res, AP4_Atom *&isum) {
  bool zip = (y0 == 1);
  bool from =
      (y0 == 1 &&
       ((res >> 32) ==
        0)); // create the atom if ( GetContext ( ) == AP4_ATOM_TYPE_STSD ) { //
             // sample entry if ( zip ) return AP4_ERROR_INVALID_FORMAT ; switch
             // ( temp ) { case AP4_ATOM_TYPE_MP4A : isum = new
             // AP4_Mp4aSampleEntry ( y0 , stream , * this ) ; break ; case
             // AP4_ATOM_TYPE_MP4V : isum = new AP4_Mp4vSampleEntry ( y0 ,
             // stream , * this ) ; break ; case AP4_ATOM_TYPE_MP4S : isum = new
             // AP4_Mp4sSampleEntry ( y0 , stream , * this ) ; break ; case
             // AP4_ATOM_TYPE_ENCA : isum = new AP4_EncaSampleEntry ( y0 ,
             // stream , * this ) ; break ; case AP4_ATOM_TYPE_ENCV : isum = new
             // AP4_EncvSampleEntry ( y0 , stream , * this ) ; break ; case
             // AP4_ATOM_TYPE_DRMS : isum = new AP4_DrmsSampleEntry ( y0 ,
             // stream , * this ) ; break ; case AP4_ATOM_TYPE_DRMI : isum = new
             // AP4_DrmiSampleEntry ( y0 , stream , * this ) ; break ; case
             // AP4_ATOM_TYPE_AVC1 : case AP4_ATOM_TYPE_AVC2 : case
             // AP4_ATOM_TYPE_AVC3 : case AP4_ATOM_TYPE_AVC4 : case
             // AP4_ATOM_TYPE_DVAV : case AP4_ATOM_TYPE_DVA1 : isum = new
             // AP4_AvcSampleEntry ( temp , y0 , stream , * this ) ; break ;
             // case AP4_ATOM_TYPE_HEV1 : case AP4_ATOM_TYPE_HVC1 : case
             // AP4_ATOM_TYPE_DVHE : case AP4_ATOM_TYPE_DVH1 : isum = new
             // AP4_HevcSampleEntry ( temp , y0 , stream , * this ) ; break ;
             // case AP4_ATOM_TYPE_ALAC : case AP4_ATOM_TYPE_AC_3 : case
             // AP4_ATOM_TYPE_EC_3 : case AP4_ATOM_TYPE_DTSC : case
             // AP4_ATOM_TYPE_DTSH : case AP4_ATOM_TYPE_DTSL : case
             // AP4_ATOM_TYPE_DTSE : isum = new AP4_AudioSampleEntry ( temp , y0
             // , stream , * this ) ; break ; case AP4_ATOM_TYPE_RTP_ : isum =
             // new AP4_RtpHintSampleEntry ( y0 , stream , * this ) ; break ;
             // case AP4_ATOM_TYPE_STPP : isum = new AP4_SubtitleSampleEntry (
             // temp , y0 , stream , * this ) ; break ; default : { // try all
             // the external type handlers AP4_List < TypeHandler > : : Item *
             // opcode = m_TypeHandlers . FirstItem ( ) ; while ( opcode ) {
             // TypeHandler * uc = opcode -> GetData ( ) ; if ( AP4_SUCCEEDED (
             // uc -> CreateAtom ( temp , y0 , stream , GetContext ( ) , isum )
             // ) ) { break ; } opcode = opcode -> GetNext ( ) ; } // no custom
             // handler, create a generic entry if ( isum == NULL ) { isum = new
             // AP4_UnknownSampleEntry ( temp , ( AP4_UI32 ) res , stream ) ; }
             // break ; } } } else { // regular atom switch ( temp ) { case
             // AP4_ATOM_TYPE_MOOV : if ( zip ) return AP4_ERROR_INVALID_FORMAT
             // ; isum = AP4_MoovAtom : : Create ( y0 , stream , * this ) ;
             // break ; case AP4_ATOM_TYPE_MVHD : if ( zip ) return
             // AP4_ERROR_INVALID_FORMAT ; isum = AP4_MvhdAtom : : Create ( y0 ,
             // stream ) ; break ; case AP4_ATOM_TYPE_MEHD : if ( zip ) return
             // AP4_ERROR_INVALID_FORMAT ; isum = AP4_MehdAtom : : Create ( y0 ,
             // stream ) ; break ; case AP4_ATOM_TYPE_MFHD : if ( zip ) return
             // AP4_ERROR_INVALID_FORMAT ; isum = AP4_MfhdAtom : : Create ( y0 ,
             // stream ) ; break ; case AP4_ATOM_TYPE_TRAK : if ( zip ) return
             // AP4_ERROR_INVALID_FORMAT ; isum = AP4_TrakAtom : : Create ( y0 ,
             // stream , * this ) ; break ; case AP4_ATOM_TYPE_TREX : if ( zip )
             // return AP4_ERROR_INVALID_FORMAT ; isum = AP4_TrexAtom : : Create
             // ( y0 , stream ) ; break ; case AP4_ATOM_TYPE_HDLR : if ( zip )
             // return AP4_ERROR_INVALID_FORMAT ; isum = AP4_HdlrAtom : : Create
             // ( y0 , stream ) ; break ; case AP4_ATOM_TYPE_TKHD : if ( zip )
             // return AP4_ERROR_INVALID_FORMAT ; isum = AP4_TkhdAtom : : Create
             // ( y0 , stream ) ; break ; case AP4_ATOM_TYPE_TFHD : if ( zip )
             // return AP4_ERROR_INVALID_FORMAT ; isum = AP4_TfhdAtom : : Create
             // ( y0 , stream ) ; break ; case AP4_ATOM_TYPE_TRUN : if ( zip )
             // return AP4_ERROR_INVALID_FORMAT ; isum = AP4_TrunAtom : : Create
             // ( y0 , stream ) ; break ; case AP4_ATOM_TYPE_TFRA : if ( zip )
             // return AP4_ERROR_INVALID_FORMAT ; isum = AP4_TfraAtom : : Create
             // ( y0 , stream ) ; break ; case AP4_ATOM_TYPE_MFRO : if ( zip )
             // return AP4_ERROR_INVALID_FORMAT ; isum = AP4_MfroAtom : : Create
             // ( y0 , stream ) ; break ; case AP4_ATOM_TYPE_MDHD : if ( zip )
             // return AP4_ERROR_INVALID_FORMAT ; isum = AP4_MdhdAtom : : Create
             // ( y0 , stream ) ; break ; case AP4_ATOM_TYPE_STSD : if ( zip )
             // return AP4_ERROR_INVALID_FORMAT ; isum = AP4_StsdAtom : : Create
             // ( y0 , stream , * this ) ; break ; case AP4_ATOM_TYPE_STSC : if
             // ( zip ) return AP4_ERROR_INVALID_FORMAT ; isum = AP4_StscAtom :
             // : Create ( y0 , stream ) ; break ; case AP4_ATOM_TYPE_STCO : if
             // ( zip ) return AP4_ERROR_INVALID_FORMAT ; isum = AP4_StcoAtom :
             // : Create ( y0 , stream ) ; break ; case AP4_ATOM_TYPE_CO64 : if
             // ( zip ) return AP4_ERROR_INVALID_FORMAT ; isum = AP4_Co64Atom :
             // : Create ( y0 , stream ) ; break ; case AP4_ATOM_TYPE_STSZ : if
             // ( zip ) return AP4_ERROR_INVALID_FORMAT ; isum = AP4_StszAtom :
             // : Create ( y0 , stream ) ; break ; case AP4_ATOM_TYPE_STZ2 : if
             // ( zip ) return AP4_ERROR_INVALID_FORMAT ; isum = AP4_Stz2Atom :
             // : Create ( y0 , stream ) ; break ; case AP4_ATOM_TYPE_STTS : if
             // ( zip ) return AP4_ERROR_INVALID_FORMAT ; isum = AP4_SttsAtom :
             // : Create ( y0 , stream ) ; break ; case AP4_ATOM_TYPE_CTTS : if
             // ( zip ) return AP4_ERROR_INVALID_FORMAT ; isum = AP4_CttsAtom :
             // : Create ( y0 , stream ) ; break ; case AP4_ATOM_TYPE_STSS : if
             // ( zip ) return AP4_ERROR_INVALID_FORMAT ; isum = AP4_StssAtom :
             // : Create ( y0 , stream ) ; break ; case AP4_ATOM_TYPE_IODS : if
             // ( zip ) return AP4_ERROR_INVALID_FORMAT ; isum = AP4_IodsAtom :
             // : Create ( y0 , stream ) ; break ; case AP4_ATOM_TYPE_ESDS : if
             // ( zip ) return AP4_ERROR_INVALID_FORMAT ; isum = AP4_EsdsAtom :
             // : Create ( y0 , stream ) ; break ; case AP4_ATOM_TYPE_AVCC : if
             // ( zip ) return AP4_ERROR_INVALID_FORMAT ; isum = AP4_AvccAtom :
             // : Create ( y0 , stream ) ; break ; case AP4_ATOM_TYPE_HVCC : if
             // ( zip ) return AP4_ERROR_INVALID_FORMAT ; isum = AP4_HvccAtom :
             // : Create ( y0 , stream ) ; break ; case AP4_ATOM_TYPE_DVCC : if
             // ( zip ) return AP4_ERROR_INVALID_FORMAT ; isum = AP4_DvccAtom :
             // : Create ( y0 , stream ) ; break ; case AP4_ATOM_TYPE_HVCE : if
             // ( zip ) return AP4_ERROR_INVALID_FORMAT ; isum = AP4_HvccAtom :
             // : Create ( y0 , stream ) ; isum -> SetType ( AP4_ATOM_TYPE_HVCE
             // ) ; break ; case AP4_ATOM_TYPE_AVCE : if ( zip ) return
             // AP4_ERROR_INVALID_FORMAT ; isum = AP4_AvccAtom : : Create ( y0 ,
             // stream ) ; isum -> SetType ( AP4_ATOM_TYPE_AVCE ) ; break ; #if
             // ! defined ( AP4_CONFIG_MINI_BUILD )  case AP4_ATOM_TYPE_UUID : {
             // AP4_UI08 index [ 16 ] ; AP4_Result sequence = stream . Read (
             // index , 16 ) ; if ( AP4_FAILED ( sequence ) ) return sequence ;
             // if ( AP4_CompareMemory ( index ,
             // AP4_UUID_PIFF_TRACK_ENCRYPTION_ATOM , 16 ) == 0 ) { isum =
             // AP4_PiffTrackEncryptionAtom : : Create ( ( AP4_UI32 ) res ,
             // stream ) ; } else if ( AP4_CompareMemory ( index ,
             // AP4_UUID_PIFF_SAMPLE_ENCRYPTION_ATOM , 16 ) == 0 ) { isum =
             // AP4_PiffSampleEncryptionAtom : : Create ( ( AP4_UI32 ) res ,
             // stream ) ; } else { isum = new AP4_UnknownUuidAtom ( res , index
             // , stream ) ; } break ; } case AP4_ATOM_TYPE_8ID_ : isum = new
             // AP4_NullTerminatedStringAtom ( temp , res , stream ) ; break ;
             // case AP4_ATOM_TYPE_8BDL : if ( zip ) return
             // AP4_ERROR_INVALID_FORMAT ; isum = AP4_8bdlAtom : : Create ( y0 ,
             // stream ) ; break ; case AP4_ATOM_TYPE_DREF : if ( zip ) return
             // AP4_ERROR_INVALID_FORMAT ; isum = AP4_DrefAtom : : Create ( y0 ,
             // stream , * this ) ; break ; case AP4_ATOM_TYPE_URL : if ( zip )
             // return AP4_ERROR_INVALID_FORMAT ; isum = AP4_UrlAtom : : Create
             // ( y0 , stream ) ; break ; case AP4_ATOM_TYPE_ELST : if ( zip )
             // return AP4_ERROR_INVALID_FORMAT ; isum = AP4_ElstAtom : : Create
             // ( y0 , stream ) ; break ; case AP4_ATOM_TYPE_VMHD : if ( zip )
             // return AP4_ERROR_INVALID_FORMAT ; isum = AP4_VmhdAtom : : Create
             // ( y0 , stream ) ; break ; case AP4_ATOM_TYPE_SMHD : if ( zip )
             // return AP4_ERROR_INVALID_FORMAT ; isum = AP4_SmhdAtom : : Create
             // ( y0 , stream ) ; break ; case AP4_ATOM_TYPE_NMHD : if ( zip )
             // return AP4_ERROR_INVALID_FORMAT ; isum = AP4_NmhdAtom : : Create
             // ( y0 , stream ) ; break ; case AP4_ATOM_TYPE_STHD : if ( zip )
             // return AP4_ERROR_INVALID_FORMAT ; isum = AP4_SthdAtom : : Create
             // ( y0 , stream ) ; break ; case AP4_ATOM_TYPE_HMHD : if ( zip )
             // return AP4_ERROR_INVALID_FORMAT ; isum = AP4_HmhdAtom : : Create
             // ( y0 , stream ) ; break ; case AP4_ATOM_TYPE_FRMA : if ( zip )
             // return AP4_ERROR_INVALID_FORMAT ; isum = AP4_FrmaAtom : : Create
             // ( y0 , stream ) ; break ; case AP4_ATOM_TYPE_SCHM : if ( zip )
             // return AP4_ERROR_INVALID_FORMAT ; isum = AP4_SchmAtom : : Create
             // ( y0 , & m_ContextStack , stream ) ; break ; case
             // AP4_ATOM_TYPE_FTYP : if ( zip ) return AP4_ERROR_INVALID_FORMAT
             // ; isum = AP4_FtypAtom : : Create ( y0 , stream ) ; break ; case
             // AP4_ATOM_TYPE_TIMS : if ( zip ) return AP4_ERROR_INVALID_FORMAT
             // ; isum = AP4_TimsAtom : : Create ( y0 , stream ) ; break ; case
             // AP4_ATOM_TYPE_SDP_ : if ( zip ) return AP4_ERROR_INVALID_FORMAT
             // ; isum = AP4_SdpAtom : : Create ( y0 , stream ) ; break ; case
             // AP4_ATOM_TYPE_IKMS : if ( zip ) return AP4_ERROR_INVALID_FORMAT
             // ; isum = AP4_IkmsAtom : : Create ( y0 , stream ) ; break ; case
             // AP4_ATOM_TYPE_ISFM : if ( zip ) return AP4_ERROR_INVALID_FORMAT
             // ; isum = AP4_IsfmAtom : : Create ( y0 , stream ) ; break ; case
             // AP4_ATOM_TYPE_ISLT : if ( zip ) return AP4_ERROR_INVALID_FORMAT
             // ; isum = AP4_IsltAtom : : Create ( y0 , stream ) ; break ; case
             // AP4_ATOM_TYPE_ODHE : if ( zip ) return AP4_ERROR_INVALID_FORMAT
             // ; isum = AP4_OdheAtom : : Create ( y0 , stream , * this ) ;
             // break ; case AP4_ATOM_TYPE_OHDR : if ( zip ) return
             // AP4_ERROR_INVALID_FORMAT ; isum = AP4_OhdrAtom : : Create ( y0 ,
             // stream , * this ) ; break ; case AP4_ATOM_TYPE_ODDA : isum =
             // AP4_OddaAtom : : Create ( res , stream ) ; break ; case
             // AP4_ATOM_TYPE_ODAF : if ( zip ) return AP4_ERROR_INVALID_FORMAT
             // ; isum = AP4_OdafAtom : : Create ( y0 , stream ) ; break ; case
             // AP4_ATOM_TYPE_GRPI : if ( zip ) return AP4_ERROR_INVALID_FORMAT
             // ; isum = AP4_GrpiAtom : : Create ( y0 , stream ) ; break ; case
             // AP4_ATOM_TYPE_IPRO : if ( zip ) return AP4_ERROR_INVALID_FORMAT
             // ; isum = AP4_IproAtom : : Create ( y0 , stream , * this ) ;
             // break ; case AP4_ATOM_TYPE_RTP_ : if ( zip ) return
             // AP4_ERROR_INVALID_FORMAT ; isum = AP4_RtpAtom : : Create ( y0 ,
             // stream ) ; break ; case AP4_ATOM_TYPE_TFDT : if ( zip ) return
             // AP4_ERROR_INVALID_FORMAT ; isum = AP4_TfdtAtom : : Create ( y0 ,
             // stream ) ; break ; case AP4_ATOM_TYPE_TENC : if ( zip ) return
             // AP4_ERROR_INVALID_FORMAT ; isum = AP4_TencAtom : : Create ( y0 ,
             // stream ) ; break ; case AP4_ATOM_TYPE_SENC : if ( zip ) return
             // AP4_ERROR_INVALID_FORMAT ; isum = AP4_SencAtom : : Create ( y0 ,
             // stream ) ; break ; case AP4_ATOM_TYPE_SAIZ : if ( zip ) return
             // AP4_ERROR_INVALID_FORMAT ; isum = AP4_SaizAtom : : Create ( y0 ,
             // stream ) ; break ; case AP4_ATOM_TYPE_SAIO : if ( zip ) return
             // AP4_ERROR_INVALID_FORMAT ; isum = AP4_SaioAtom : : Create ( y0 ,
             // stream ) ; break ; case AP4_ATOM_TYPE_PDIN : if ( zip ) return
             // AP4_ERROR_INVALID_FORMAT ; isum = AP4_PdinAtom : : Create ( y0 ,
             // stream ) ; break ; case AP4_ATOM_TYPE_BLOC : if ( zip ) return
             // AP4_ERROR_INVALID_FORMAT ; isum = AP4_BlocAtom : : Create ( y0 ,
             // stream ) ; break ; case AP4_ATOM_TYPE_AINF : if ( zip ) return
             // AP4_ERROR_INVALID_FORMAT ; isum = AP4_AinfAtom : : Create ( y0 ,
             // stream ) ; break ; case AP4_ATOM_TYPE_PSSH : if ( zip ) return
             // AP4_ERROR_INVALID_FORMAT ; isum = AP4_PsshAtom : : Create ( y0 ,
             // stream ) ; break ; case AP4_ATOM_TYPE_SIDX : if ( zip ) return
             // AP4_ERROR_INVALID_FORMAT ; isum = AP4_SidxAtom : : Create ( y0 ,
             // stream ) ; break ; case AP4_ATOM_TYPE_SBGP : if ( zip ) return
             // AP4_ERROR_INVALID_FORMAT ; isum = AP4_SbgpAtom : : Create ( y0 ,
             // stream ) ; break ; case AP4_ATOM_TYPE_SGPD : if ( zip ) return
             // AP4_ERROR_INVALID_FORMAT ; isum = AP4_SgpdAtom : : Create ( y0 ,
             // stream ) ; break ; case AP4_ATOM_TYPE_MKID : if ( zip ) return
             // AP4_ERROR_INVALID_FORMAT ; if ( GetContext ( ) ==
             // AP4_ATOM_TYPE_MARL ) { isum = AP4_MkidAtom : : Create ( y0 ,
             // stream ) ; } break ; case AP4_ATOM_TYPE_DEC3 : if ( zip ) return
             // AP4_ERROR_INVALID_FORMAT ; if ( GetContext ( ) ==
             // AP4_ATOM_TYPE_EC_3 || GetContext ( ) == AP4_ATOM_TYPE_ENCA ) {
             // isum = AP4_Dec3Atom : : Create ( y0 , stream ) ; } break ; //
             // track ref types case AP4_ATOM_TYPE_HINT : case
             // AP4_ATOM_TYPE_CDSC : case AP4_ATOM_TYPE_SYNC : case
             // AP4_ATOM_TYPE_MPOD : case AP4_ATOM_TYPE_DPND : case
             // AP4_ATOM_TYPE_IPIR : case AP4_ATOM_TYPE_ALIS : case
             // AP4_ATOM_TYPE_CHAP : if ( GetContext ( ) == AP4_ATOM_TYPE_TREF )
             // { if ( zip ) return AP4_ERROR_INVALID_FORMAT ; isum =
             // AP4_TrefTypeAtom : : Create ( temp , y0 , stream ) ; } break ;
             // #endif // AP4_CONFIG_MINI_BUILD // container atoms case
             // AP4_ATOM_TYPE_MOOF : case AP4_ATOM_TYPE_MVEX : case
             // AP4_ATOM_TYPE_TRAF : case AP4_ATOM_TYPE_TREF : case
             // AP4_ATOM_TYPE_MFRA : case AP4_ATOM_TYPE_HNTI : case
             // AP4_ATOM_TYPE_STBL : case AP4_ATOM_TYPE_MDIA : case
             // AP4_ATOM_TYPE_DINF : case AP4_ATOM_TYPE_MINF : case
             // AP4_ATOM_TYPE_SCHI : case AP4_ATOM_TYPE_SINF : case
             // AP4_ATOM_TYPE_UDTA : case AP4_ATOM_TYPE_ILST : case
             // AP4_ATOM_TYPE_EDTS : case AP4_ATOM_TYPE_MDRI : case
             // AP4_ATOM_TYPE_WAVE : if ( zip ) return AP4_ERROR_INVALID_FORMAT
             // ; isum = AP4_ContainerAtom : : Create ( temp , res , false ,
             // from , stream , * this ) ; break ; // containers, only at the
             // top case AP4_ATOM_TYPE_MARL : if ( GetContext ( ) == 0 ) { isum
             // = AP4_ContainerAtom : : Create ( temp , res , false , from ,
             // stream , * this ) ; } break ; // full container atoms case
             // AP4_ATOM_TYPE_META : case AP4_ATOM_TYPE_ODRM : case
             // AP4_ATOM_TYPE_ODKM : isum = AP4_ContainerAtom : : Create ( temp
             // , res , true , from , stream , * this ) ; break ; case
             // AP4_ATOM_TYPE_FREE : case AP4_ATOM_TYPE_WIDE : case
             // AP4_ATOM_TYPE_MDAT : // generic atoms break ; default : { // try
             // all the external type handlers AP4_List < TypeHandler > : : Item
             // * opcode = m_TypeHandlers . FirstItem ( ) ; while ( opcode ) {
             // TypeHandler * uc = opcode -> GetData ( ) ; if ( AP4_SUCCEEDED (
             // uc -> CreateAtom ( temp , y0 , stream , GetContext ( ) , isum )
             // ) ) { break ; } opcode = opcode -> GetNext ( ) ; } break ; } } }
             // return AP4_SUCCESS ; }