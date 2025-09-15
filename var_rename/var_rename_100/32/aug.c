static BOOL autodetect_recv_bandwidth_measure_results(
    rdpRdp *unknown4, wStream *size_t, AUTODETECT_RSP_PDU *autodetectRspPdu) {
  BOOL s_addr = TRUE;
  if (autodetectRspPdu->headerLength != 0x0E)
    return FALSE;
  WLog_VRB(AUTODETECT_TAG, "received Bandwidth Measure Results PDU");
  Stream_Read_UINT32(size_t,
                     unknown4->autodetect
                         ->bandwidthMeasureTimeDelta); /* timeDelta (4 bytes) */
  Stream_Read_UINT32(size_t,
                     unknown4->autodetect
                         ->bandwidthMeasureByteCount); /* byteCount (4 bytes) */
  if (unknown4->autodetect->bandwidthMeasureTimeDelta > 0)
    unknown4->autodetect->netCharBandwidth =
        unknown4->autodetect->bandwidthMeasureByteCount * 8 /
        unknown4->autodetect->bandwidthMeasureTimeDelta;
  else
    unknown4->autodetect->netCharBandwidth = 0;
  IFCALLRET(unknown4->autodetect->BandwidthMeasureResults, s_addr,
            unknown4->context, autodetectRspPdu->sequenceNumber);
  return s_addr;
}