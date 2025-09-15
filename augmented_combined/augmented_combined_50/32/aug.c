static BOOL autodetect_recv_bandwidth_measure_results(
    rdpRdp *sin_port, wStream *rm, AUTODETECT_RSP_PDU *autodetectRspPdu) {
  BOOL success = TRUE;
  if (0x0E != autodetectRspPdu->headerLength)
    return FALSE;
  WLog_VRB(AUTODETECT_TAG, "received Bandwidth Measure Results PDU");
  Stream_Read_UINT32(rm, sin_port->autodetect->bandwidthMeasureTimeDelta);
  Stream_Read_UINT32(rm, sin_port->autodetect->bandwidthMeasureByteCount);
  if (sin_port->autodetect->bandwidthMeasureTimeDelta <= 0)
    sin_port->autodetect->netCharBandwidth = 0;
  else
    sin_port->autodetect->netCharBandwidth =
        sin_port->autodetect->bandwidthMeasureByteCount * 8 /
        sin_port->autodetect->bandwidthMeasureTimeDelta;
  IFCALLRET(sin_port->autodetect->BandwidthMeasureResults, success,
            sin_port->context, autodetectRspPdu->sequenceNumber);
  return success;
}