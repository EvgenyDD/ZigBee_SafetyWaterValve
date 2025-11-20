#include "OSAL.h"
#include "OSAL_Tasks.h"
#include "ZComDef.h"
#include "hal_drivers.h"
#include "APS.h"
#include "ZDApp.h"
#include "nwk.h"
#include "bdb_interface.h"
#include "debug.h"

#if !defined(DISABLE_GREENPOWER_BASIC_PROXY) && (ZG_BUILD_RTR_TYPE)
#include "gp_common.h"
#endif
#if defined(ZIGBEE_FREQ_AGILITY) || defined(ZIGBEE_PANID_CONFLICT)
#include "ZDNwkMgr.h"
#endif
#if defined(ZIGBEE_FRAGMENTATION)
#include "aps_frag.h"
#endif

#include "zcl_app.h"

// The order in this table must be identical to the task initialization calls below in osalInitTask.
const pTaskEventHandlerFn tasksArr[] = {
	macEventLoop,
	nwk_event_loop,
#if !defined(DISABLE_GREENPOWER_BASIC_PROXY) && (ZG_BUILD_RTR_TYPE)
	gp_event_loop,
#endif
	Hal_ProcessEvent,
	APS_event_loop,
#if defined(ZIGBEE_FRAGMENTATION)
	APSF_ProcessEvent,
#endif
	ZDApp_event_loop,
#if defined(ZIGBEE_FREQ_AGILITY) || defined(ZIGBEE_PANID_CONFLICT)
	ZDNwkMgr_event_loop,
#endif
	zcl_event_loop,
	bdb_event_loop,
	zcl_app_event_loop,
	debug_poll,
};

const uint8 tasksCnt = sizeof(tasksArr) / sizeof(tasksArr[0]);
uint16 *tasksEvents;

void osalInitTasks(void)
{
	uint8 taskID = 0;

	debug_init();

	tasksEvents = (uint16 *)osal_mem_alloc(sizeof(uint16) * tasksCnt);
	osal_memset(tasksEvents, 0, (sizeof(uint16) * tasksCnt));

	macTaskInit(taskID++);
	nwk_init(taskID++);
#if !defined(DISABLE_GREENPOWER_BASIC_PROXY) && (ZG_BUILD_RTR_TYPE)
	gp_Init(taskID++);
#endif
	Hal_Init(taskID++);
	APS_Init(taskID++);
#if defined(ZIGBEE_FRAGMENTATION)
	APSF_Init(taskID++);
#endif
	ZDApp_Init(taskID++);
#if defined(ZIGBEE_FREQ_AGILITY) || defined(ZIGBEE_PANID_CONFLICT)
	ZDNwkMgr_Init(taskID++);
#endif
	zcl_Init(taskID++);
	bdb_Init(taskID++);
	zcl_app_init(taskID++);
	uint8 dbg_tsk_id = taskID++;
	osal_start_timerEx(dbg_tsk_id, 1, 500);
}