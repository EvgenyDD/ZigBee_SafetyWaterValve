
#include "zcl_app.h"
#include "ZDApp.h"
#include "bdb_interface.h"
#include "debug.h"
#include "zcl_ha.h"
#include "zcl_ss.h"

#define _EP 1

#define RW (R | ACCESS_CONTROL_WRITE | ACCESS_CONTROL_AUTH_WRITE)
#define R ACCESS_CONTROL_READ

#define EVT_AUTO_UPDATE 0x0010

#define DEFAULT_COMISSIONING_MODE (BDB_COMMISSIONING_MODE_NWK_STEERING |  \
								   BDB_COMMISSIONING_MODE_NWK_FORMATION | \
								   BDB_COMMISSIONING_MODE_FINDING_BINDING)

static const cId_t zcl_app_in_clust_list[] = {ZCL_CLUSTER_ID_SS_IAS_ZONE};
static SimpleDescriptionFormat_t zcl_app_simple_desc = {
	_EP,															  //  int Endpoint;
	ZCL_HA_PROFILE_ID,												  //  profile ID
	ZCL_HA_DEVICEID_IAS_WARNING_DEVICE,								  //  uint16 AppDeviceId;
	1,																  //  int   AppDevVer:4;
	0,																  //  int   AppFlags:4;
	sizeof(zcl_app_in_clust_list) / sizeof(zcl_app_in_clust_list[0]), //  byte  AppNumInClusters;
	(cId_t *)zcl_app_in_clust_list,									  //  byte *pAppInClusterList;
	0,																  //  byte  AppNumInClusters;
	NULL															  //  byte *pAppInClusterList;
};

static byte zcl_app_task_id;

static ZStatus_t zcl_app_chng_notf(zclZoneChangeNotif_t *pCmd, afAddrType_t *srcAddr)
{
	print_str_uint("=== notf:", pCmd->zoneStatus, 16, 0);
	print_str_uint("", pCmd->zoneID, 16, 0);
	print_str_uint("", srcAddr->addr.shortAddr, 16, 0);
	print_str_uint("", srcAddr->endPoint, 16, 0);
	print_str_uint("", srcAddr->panId, 16, 1);
	return SUCCESS;
}

static zclSS_AppCallbacks_t zcl_app_ss_cmd_cb = {
	zcl_app_chng_notf, // Change Notification command
	NULL,			   // Enroll Request command
	NULL,			   // Enroll Reponse command
	NULL,			   // Initiate Normal Operation Mode command
	NULL,			   // Initiate Test Mode command
	NULL,			   // Arm command
	NULL,			   // Bypass command
	NULL,			   // Emergency command
	NULL,			   // Fire command
	NULL,			   // Panic command
	NULL,			   // Get Zone ID Map command
	NULL,			   // Get Zone Information Command
	NULL,			   // Get Panel Status Command
	NULL,			   // Get Bypassed Zone List Command
	NULL,			   // Get Zone Status Command
	NULL,			   // ArmResponse command
	NULL,			   // Get Zone ID Map Response command
	NULL,			   // Get Zone Information Response command
	NULL,			   // Zone Status Changed command
	NULL,			   // Panel Status Changed command
	NULL,			   // Get Panel Status Response command
	NULL,			   // Set Bypassed Zone List command
	NULL,			   // Bypass Response command
	NULL,			   // Get Zone Status Response command
	NULL,			   // Start Warning command
	NULL			   // Squawk command
};

static void ZDApp_ProcessMsgCBs(zdoIncomingMsg_t *inMsg)
{
	switch(inMsg->clusterID)
	{
	case Device_annce:
	{
		print_str("==== Device_annce MAIN ====\n");
		uint8 *msg = inMsg->asdu;
		print_str_uint("\tnwk addr", BUILD_UINT16(msg[0], msg[1]), 16, 1);
		msg += 2;
		uint8 extAddr[Z_EXTADDR_LEN];
		osal_cpyExtAddr(extAddr, msg);
		msg += Z_EXTADDR_LEN;
		print_str_uint("\tcap", *msg, 16, 1);
		break;
	}

	case Node_Desc_req:
	{
		print_str("==== Node Desc MAIN ====\n");
		uint16 aoi = BUILD_UINT16(inMsg->asdu[0], inMsg->asdu[1]);
		NodeDescriptorFormat_t *desc = NULL;
		if(aoi == ZDAppNwkAddr.addr.shortAddr)
		{
			desc = &ZDO_Config_Node_Descriptor;
		}
		if(desc != NULL)
		{
			print_str_uint("\tnwk addr", aoi, 16, 1);
			print_str_uint("\tcmpl desc av", desc->ComplexDescAvail, 16, 1);
			print_str_uint("\tusr desc av", desc->UserDescAvail, 16, 1);
			print_str_uint("\tlog type", desc->LogicalType, 16, 1);
			print_str_uint("\tfb", desc->FrequencyBand, 16, 1);
			print_str_uint("\tapsflg", desc->APSFlags, 16, 1);
			print_str_uint("\tcap", desc->CapabilityFlags, 16, 1);
			print_str_uint("\tmf", desc->ManufacturerCode[0], 16, 0);
			print_str_uint("", desc->ManufacturerCode[1], 16, 1);
			print_str_uint("\tmbs", desc->MaxBufferSize, 16, 1);
			print_str_uint("\tmits", desc->MaxInTransferSize[0], 16, 0);
			print_str_uint("", desc->MaxInTransferSize[1], 16, 1);
			print_str_uint("\tsm", LO_UINT16(desc->ServerMask), 16, 1);
			print_str_uint("\tsm", HI_UINT16(desc->ServerMask), 16, 1);
			print_str_uint("\tmots", desc->MaxOutTransferSize[0], 16, 0);
			print_str_uint("", desc->MaxOutTransferSize[1], 16, 1);
			print_str_uint("\tdesccap", desc->DescriptorCapability, 16, 1);
		}
		break;
	}
	}
}

static void cb_comm_sts(bdbCommissioningModeMsg_t *bdbCommissioningModeMsg)
{
	switch(bdbCommissioningModeMsg->bdbCommissioningMode)
	{
	case BDB_COMMISSIONING_FORMATION:
		if(bdbCommissioningModeMsg->bdbCommissioningStatus == BDB_COMMISSIONING_SUCCESS)
		{
			print_str("Comm form OK\n");
			bdb_StartCommissioning(BDB_COMMISSIONING_MODE_NWK_STEERING | bdbCommissioningModeMsg->bdbRemainingCommissioningModes);
			print_str("Comm form steering...\n");
		}
		else
		{
			print_str_uint("Comm form:", bdbCommissioningModeMsg->bdbCommissioningStatus, 16, 1); // Want to try other channels? try with bdb_setChannelAttribute
		}
		break;

	case BDB_COMMISSIONING_NWK_STEERING:
		if(bdbCommissioningModeMsg->bdbCommissioningStatus == BDB_COMMISSIONING_SUCCESS)
		{
			print_str("Comm nwk steering\n"); // We are on the nwk, what now?
		}
		else
		{
			print_str_uint("Comm nwk steering:", bdbCommissioningModeMsg->bdbCommissioningStatus, 16, 1);
		}
		break;

	case BDB_COMMISSIONING_FINDING_BINDING:
		if(bdbCommissioningModeMsg->bdbCommissioningStatus == BDB_COMMISSIONING_SUCCESS)
		{
			print_str("Comm FB\n");
		}
		else
		{
			print_str_uint("Comm FB:", bdbCommissioningModeMsg->bdbCommissioningStatus, 16, 1); // retry?, wait for user interaction?
		}
		break;
	case BDB_COMMISSIONING_INITIALIZATION: break;
	}

	if((bdbCommissioningModeMsg->bdbCommissioningStatus != BDB_COMMISSIONING_IN_PROGRESS) && (bdbCommissioningModeMsg->bdbRemainingCommissioningModes == 0))
	{
		print_str("Comm ended\n");
	}
}

static void zclSampleLight_ProcessIncomingMsg(zclIncomingMsg_t *pInMsg) // Process ZCL Foundation incoming message
{
	switch(pInMsg->zclHdr.commandID)
	{
	case ZCL_CMD_REPORT:
	{
		zclReportCmd_t *rpt = (zclReportCmd_t *)pInMsg->attrCmd;
		for(int i = 0; i < rpt->numAttr; i++)
		{
			if(rpt->attrList[i].attrID == ATTRID_POWER_CFG_BATTERY_VOLTAGE && rpt->attrList[i].dataType == ZCL_DATATYPE_UINT8)
			{
				print_str_uint("\tbat VOLT", rpt->attrList[i].attrData[0], 10, 1); // 0.1V
			}
			else if(rpt->attrList[i].attrID == ATTRID_POWER_CFG_BATTERY_PERCENTAGE_REMAINING && rpt->attrList[i].dataType == ZCL_DATATYPE_UINT8)
			{
				print_str_uint("\tbat PERC", rpt->attrList[i].attrData[0], 10, 1); // 0.5%
			}
			else
			{
				print_str_uint("zcl cmd reprt", pInMsg->srcAddr.addr.shortAddr, 16, 0);
				print_str_uint("attr cnt", rpt->numAttr, 16, 1);
				print_str_uint("\tunkn attr", rpt->attrList[i].attrID, 16, 0);
				print_str_uint("dt", rpt->attrList[i].dataType, 16, 1);
			}
		}
		break;
	}

	case ZCL_CMD_CONFIG_REPORT:
	case ZCL_CMD_CONFIG_REPORT_RSP:
	case ZCL_CMD_READ_REPORT_CFG:
	case ZCL_CMD_READ_REPORT_CFG_RSP:
	default: break;
	}

	if(pInMsg->attrCmd) osal_mem_free(pInMsg->attrCmd);
}

static bool zcl_app_binder = FALSE;

static CONST zclAttrRec_t zcl_app_attr[] = {
	{ZCL_CLUSTER_ID_GEN_ON_OFF, {ATTRID_ON_OFF, ZCL_DATATYPE_BOOLEAN, RW, (void *)&zcl_app_binder}},
};

void zcl_app_init(byte task_id)
{
	zcl_app_task_id = task_id;

	bdb_RegisterSimpleDescriptor(&zcl_app_simple_desc);
	zclSS_RegisterCmdCallbacks(_EP, &zcl_app_ss_cmd_cb);
	zcl_registerAttrList(_EP, sizeof(zcl_app_attr) / sizeof(zcl_app_attr[0]), zcl_app_attr); // Register the application's attribute list
	zcl_registerForMsg(zcl_app_task_id);													 // rx unprocessed foundation command/response messages
	bdb_RegisterCommissioningStatusCB(cb_comm_sts);

	ZDO_RegisterForZDOMsg(zcl_app_task_id, Device_annce);
	ZDO_RegisterForZDOMsg(zcl_app_task_id, Node_Desc_req);

	bdb_StartCommissioning(BDB_COMMISSIONING_REJOIN_EXISTING_NETWORK_ON_STARTUP);
	osal_start_timerEx(zcl_app_task_id, EVT_AUTO_UPDATE, 500);
}

uint16 zcl_app_event_loop(uint8 task_id, uint16 events)
{
	if(events & SYS_EVENT_MSG)
	{
		afIncomingMSGPacket_t *MSGpkt;
		while((MSGpkt = (afIncomingMSGPacket_t *)osal_msg_receive(zcl_app_task_id)))
		{
			switch(MSGpkt->hdr.event)
			{
			case ZCL_INCOMING_MSG:
				zclSampleLight_ProcessIncomingMsg((zclIncomingMsg_t *)MSGpkt);
				break;

			case ZDO_CB_MSG:
				ZDApp_ProcessMsgCBs((zdoIncomingMsg_t *)MSGpkt);
				break;

			default: break;
			}
			osal_msg_deallocate((uint8 *)MSGpkt);
		}
		return (events ^ SYS_EVENT_MSG);
	}

	if(events & EVT_AUTO_UPDATE)
	{
		static uint8 prev_pj_dur = 0, prev_fb_remain_time = 0, prev_attempts = 0;
		uint8 pj_dur = 0, fb_remain_time = 0, attempts = 0;
		pj_dur = NLME_GetRemainingPermitJoiningDuration();
		bdb_GetFBInitiatorStatus(&fb_remain_time, &attempts);
		if(prev_pj_dur != pj_dur ||
		   prev_fb_remain_time != fb_remain_time ||
		   prev_attempts != attempts)
		{
			print_str_uint("PJ ", pj_dur, 10, 0);
			print_str_uint("", fb_remain_time, 10, 0);
			print_str_uint("", attempts, 10, 1);

			prev_pj_dur = pj_dur;
			prev_fb_remain_time = fb_remain_time;
			prev_attempts = attempts;
		}
		osal_start_timerEx(zcl_app_task_id, EVT_AUTO_UPDATE, 500);
		return events ^ EVT_AUTO_UPDATE;
	}

	return 0;
}

void zcl_app_form_network(void)
{
	uint8 comm_mode = DEFAULT_COMISSIONING_MODE;
	bdb_StartCommissioning(comm_mode);
	print_str_uint("Comm start", comm_mode, 16, 1);
}

void af_cb(aps_FrameFormat_t *aff, zAddrType_t *SrcAddress, uint16 SrcPanId,
		   NLDE_Signal_t *sig, uint8 nwkSeqNum, uint8 SecurityUse,
		   uint32 timestamp, uint8 radius)
{
	print_str("\n>>");
	print_str_uint("A ", SrcAddress->addr.shortAddr, 16, 0);
	print_str_uint("src ", SrcPanId, 16, 0);
	print_str_uint("Q ", sig->LinkQuality, 10, 0);
	print_str_uint("", sig->correlation, 10, 0);
	print_str_sint("", sig->rssi, 10, 0);

	print_str_uint("t ", nwkSeqNum, 16, 0);
	print_str_uint("s ", SecurityUse, 10, 0);
	print_str_uint("t ", timestamp, 10, 0);
	print_str_uint("r ", radius, 10, 0);
	print_str_uint("G ", aff->GroupID, 16, 0);
	print_str_uint("CL", aff->ClusterID, 16, 0);
	print_str_uint("PR", aff->ProfileID, 16, 0);
	print_str_uint("EP ", aff->DstEndPoint, 16, 0);
	print_str_uint("", aff->SrcEndPoint, 16, 0);
	// uint8 FrmCtrl;
	// uint8 XtndFrmCtrl;
	// uint16 macDestAddr;
	// uint8 wasBroadcast;
	// uint8 apsHdrLen;
	// uint8 asduLength;
	// uint8 ApsCounter;
	// uint8 transID;
	// uint8 BlkCount;
	// uint8 AckBits;
	// uint16 macSrcAddr;
	print_str_uint("SZ", aff->asduLength, 10, 0);
	for(int i = 0; i < aff->asduLength; i++)
		print_str_uint("", aff->asdu[i], 16, 0);
	print_str("\n");
}