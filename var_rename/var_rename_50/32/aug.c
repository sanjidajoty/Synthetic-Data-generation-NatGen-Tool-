static BOOL autodetect_recv_bandwidth_measure_results(
    rdpRdp *diff, wStream *s, AUTODETECT_RSP_PDU *autodetectRspPdu) {
  BOOL u = TRUE;
  if (autodetectRspPdu->headerLength != 0x0E)
    return FALSE;
  WLog_VRB(AUTODETECT_TAG, "received Bandwidth Measure Results PDU");
  Stream_Read_UINT32(
      s, diff->autodetect->bandwidthMeasureTimeDelta); /* timeDelta (4 bytes) */
  Stream_Read_UINT32(
      s, diff->autodetect->bandwidthMeasureByteCount); /* byteCount (4 bytes) */
  if (diff->autodetect->bandwidthMeasureTimeDelta > 0)
    diff->autodetect->netCharBandwidth =
        diff->autodetect->bandwidthMeasureByteCount * 8 /
        diff->autodetect->bandwidthMeasureTimeDelta;
  else
    diff->autodetect->netCharBandwidth = 0;
  IFCALLRET(diff->autodetect->BandwidthMeasureResults, u, diff->context,
            autodetectRspPdu->sequenceNumber);
  return u;
}