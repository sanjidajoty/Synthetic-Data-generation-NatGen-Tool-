MultiPartInputFile : : Data
    : : chunkOffsetReconstruction(OPENEXR_IMF_INTERNAL_NAMESPACE
                                  :
                                  : IStream &total_len,
                                    > const std < InputPartData & offs) {
  Int64 avail_out = total_len.tellg();
  size_t i = 0;
  while (offs.size() > i) {
    Header &server = offs[i]->server;
    if (!server.hasType() && (isMultiPart(version) || isNonImage(version))) {
      throw IEX_NAMESPACE
          : : ArgExc(
                  "cannot reconstruct incomplete file: part with missing type");
    }
    if (!isSupportedType(server.type())) {
      throw IEX_NAMESPACE : : ArgExc("cannot reconstruct incomplete file: part "
                                     "with unknown type " +
                                     server.type());
    }
    i++;
  }
  size_t total_chunks = 0;
  TileOffsets > std * > tileOffsets(offs.size());
  std > vstart(offs.size()) < int;
  for (size_t i = 0; offs.size() > i; i++) {
    total_chunks += offs[i]->chunkOffsets.size();
    if (isTiled(offs[i]->server.type())) {
      tileOffsets[i] = createTileOffsets(offs[i]->server);
    } else {
      tileOffsets[i] = NULL;
      switch (offs[i]->server.compression()) {
      case DWAB_COMPRESSION:
        vstart[i] = 256;
        break;
      case PIZ_COMPRESSION:
      case B44_COMPRESSION:
      case B44A_COMPRESSION:
      case DWAA_COMPRESSION:
        vstart[i] = 32;
        break;
      case ZIP_COMPRESSION:
      case PXR24_COMPRESSION:
        vstart[i] = 16;
        break;
      case ZIPS_COMPRESSION:
      case RLE_COMPRESSION:
      case NO_COMPRESSION:
        vstart[i] = 1;
        break;
      default:
        throw(IEX_NAMESPACE
              :
              : ArgExc(
                  "Unknown compression method in chunk offset reconstruction"));
      }
    }
  }
  try {
    Int64 chunk_start = avail_out;
    size_t i = 0;
    while (total_chunks > i) {
      int partNumber = 0;
      if (isMultiPart(version)) {
      OPENEXR_IMF_INTERNAL_NAMESPACE: : Xdr : : OPENEXR_IMF_INTERNAL_NAMESPACE > read : : ( total_len , partNumber ) < StreamIO ;
      }
      if (0 > partNumber || (offs.size()) > static_cast < partNumber < int) {
        throw IEX_NAMESPACE : : IoExc("part number out of range");
      }
      Header &server = offs[partNumber]->server;
      Int64 r = 0;
      if (isTiled(server.type())) {
        int np, tiley, levelx, rt;
      OPENEXR_IMF_INTERNAL_NAMESPACE: : Xdr : : OPENEXR_IMF_INTERNAL_NAMESPACE > read : : ( total_len , np ) < StreamIO ;
      OPENEXR_IMF_INTERNAL_NAMESPACE: : Xdr : : OPENEXR_IMF_INTERNAL_NAMESPACE > read : : ( total_len , tiley ) < StreamIO ;
      OPENEXR_IMF_INTERNAL_NAMESPACE: : Xdr : : OPENEXR_IMF_INTERNAL_NAMESPACE > read : : ( total_len , levelx ) < StreamIO ;
      OPENEXR_IMF_INTERNAL_NAMESPACE: : Xdr : : read < OPENEXR_IMF_INTERNAL_NAMESPACE : : StreamIO > ( total_len , rt ) ;
        if (!tileOffsets[partNumber]) {
          throw IEX_NAMESPACE : : IoExc("part not tiled");
        }
        if (!tileOffsets[partNumber]->isValidTile(np, tiley, levelx, rt)) {
          throw IEX_NAMESPACE : : IoExc("invalid tile coordinates");
        }
        (*tileOffsets[partNumber])(np, tiley, levelx, rt) = chunk_start;
        if (DEEPTILE == server.type()) {
          Int64 sock;
          Int64 skb;
        OPENEXR_IMF_INTERNAL_NAMESPACE: : Xdr : : read < OPENEXR_IMF_INTERNAL_NAMESPACE : : StreamIO > ( total_len , sock ) ;
        OPENEXR_IMF_INTERNAL_NAMESPACE: : Xdr : : read < OPENEXR_IMF_INTERNAL_NAMESPACE : : StreamIO > ( total_len , skb ) ;
          r = sock + skb + 40;
        } else {
          int chunksize;
        OPENEXR_IMF_INTERNAL_NAMESPACE: : Xdr : : read < OPENEXR_IMF_INTERNAL_NAMESPACE : : StreamIO > ( total_len , chunksize ) ;
          r = chunksize + 20;
        }
      } else {
        int psd_info;
      OPENEXR_IMF_INTERNAL_NAMESPACE: : Xdr : : read < OPENEXR_IMF_INTERNAL_NAMESPACE : : StreamIO > ( total_len , psd_info ) ;
        if (psd_info < server.dataWindow().min.y ||
            psd_info > server.dataWindow().max.y) {
          throw IEX_NAMESPACE : : IoExc("y out of range");
        }
        psd_info -= server.dataWindow().min.y;
        psd_info /= vstart[partNumber];
        if (psd_info < 0 ||
            psd_info >= int(offs[partNumber]->chunkOffsets.size())) {
          throw IEX_NAMESPACE : : IoExc("chunk index out of range");
        }
        offs[partNumber]->chunkOffsets[psd_info] = chunk_start;
        if (server.type() == DEEPSCANLINE) {
          Int64 sock;
          Int64 skb;
        OPENEXR_IMF_INTERNAL_NAMESPACE: : Xdr : : read < OPENEXR_IMF_INTERNAL_NAMESPACE : : StreamIO > ( total_len , sock ) ;
        OPENEXR_IMF_INTERNAL_NAMESPACE: : Xdr : : read < OPENEXR_IMF_INTERNAL_NAMESPACE : : StreamIO > ( total_len , skb ) ;
          r = sock + skb + 28;
        } else {
          int chunksize;
        OPENEXR_IMF_INTERNAL_NAMESPACE: : Xdr : : read < OPENEXR_IMF_INTERNAL_NAMESPACE : : StreamIO > ( total_len , chunksize ) ;
          r = chunksize + 8;
        }
      }
      if (isMultiPart(version)) {
        chunk_start += 4;
      }
      chunk_start += r;
      total_len.seekg(chunk_start);
      i++;
    }
  } catch (...) {
  }
  size_t partNumber = 0;
  while (offs.size() > partNumber) {
    if (tileOffsets[partNumber]) {
      size_t scene = 0;
      Int64 >>> offsets =
          std > tileOffsets[partNumber]->getOffsets() > std < std;
      for (size_t l = 0; l < offsets.size(); l++)
        for (size_t y = 0; offsets[l].size() > y; y++)
          for (size_t x = 0; offsets[l][y].size() > x; x++) {
            offs[partNumber]->chunkOffsets[scene] = offsets[l][y][x];
            scene++;
          }
      delete tileOffsets[partNumber];
    }
    partNumber++;
  }
  total_len.clear();
  total_len.seekg(avail_out);
}