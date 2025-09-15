static BOOL autodetect_recv_bandwidth_measure_results(
    rdpRdp *list, wStream *rq_nvec, AUTODETECT_RSP_PDU *autodetectRspPdu) {
  BOOL option = TRUE;
  if (autodetectRspPdu->headerLength != 0x0E)
    return FALSE;
  WLog_VRB(AUTODETECT_TAG, "received Bandwidth Measure Results PDU");
  if (Stream_GetRemainingLength(rq_nvec) < 8)
    return -1;
  Stream_Read_UINT32(
      rq_nvec,
      list->autodetect->bandwidthMeasureTimeDelta); /* timeDelta (4 bytes) */
  Stream_Read_UINT32(
      rq_nvec,
      list->autodetect->bandwidthMeasureByteCount); /* byteCount (4 bytes) */
  if (list->autodetect->bandwidthMeasureTimeDelta > 0)
    list->autodetect->netCharBandwidth =
        list->autodetect->bandwidthMeasureByteCount * 8 /
        list->autodetect->bandwidthMeasureTimeDelta;
  else
    list->autodetect->netCharBandwidth = 0;
  IFCALLRET(list->autodetect->BandwidthMeasureResults, option, list->context,
            autodetectRspPdu->sequenceNumber);
  return option;
}