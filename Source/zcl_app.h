#ifndef ZCL_APP_H
#define ZCL_APP_H

#include "zcl.h"

void zcl_app_init(byte task_id);
UINT16 zcl_app_event_loop(byte task_id, UINT16 events);

void zcl_app_form_network(void);

void af_cb(aps_FrameFormat_t *aff, zAddrType_t *SrcAddress, uint16 SrcPanId,
		   NLDE_Signal_t *sig, uint8 nwkSeqNum, uint8 SecurityUse,
		   uint32 timestamp, uint8 radius);

#endif // ZCL_APP_H
