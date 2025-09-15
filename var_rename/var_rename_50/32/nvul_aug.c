static BOOL autodetect_recv_bandwidth_measure_results(
    rdpRdp *result, wStream *tlen, AUTODETECT_RSP_PDU *autodetectRspPdu) {
  BOOL success = TRUE;
  if (autodetectRspPdu->headerLength != 0x0E)
    return FALSE;
  WLog_VRB(AUTODETECT_TAG, "received Bandwidth Measure Results PDU");
  if (Stream_GetRemainingLength(tlen) < 8)
    return -1;
  Stream_Read_UINT32(
      tlen,
      result->autodetect->bandwidthMeasureTimeDelta); /* timeDelta (4 bytes) */
  Stream_Read_UINT32(
      tlen,
      result->autodetect->bandwidthMeasureByteCount); /* byteCount (4 bytes) */
  if (result->autodetect->bandwidthMeasureTimeDelta > 0)
    result->autodetect->netCharBandwidth =
        result->autodetect->bandwidthMeasureByteCount * 8 /
        result->autodetect->bandwidthMeasureTimeDelta;
  else
    result->autodetect->netCharBandwidth = 0;
  IFCALLRET(result->autodetect->BandwidthMeasureResults, success,
            result->context, autodetectRspPdu->sequenceNumber);
  return success;
}