/*
 * Copyright 2025-2026 NXP
 * SPDX-License-Identifier: BSD-3-Clause
 */

/**
 * @file comm.c
 *
 */

#include "comm.h"
#include "imp_definition.h"
#include "ctx_mngr.h"
#include "evtbroker.h"
#include "ehandlers.h"
#if defined(LINUX_EMB) || defined(LINUX_PC)
#include "linux/string.h"
#include "linux/printk.h"
#include "imx95_isp_dev_pipe_cmds.h"
#include "imx95_isp_simple_fifo.h"
#include "imx95_isp_dev_pipe.h"
#else
#include "string.h"
#endif
#include "timestamps.h"

int COMM_readMessage(uint32_t channel, char * data, size_t size)
{
    static uint32_t frame_index = 0U;
    if (16 > size)
    {
        /* The protoctol allows only messages of 4 bytes for now. So it's ok to
        receive anything greater than 3 bytes */
    }

    bool report_error = false;
    uint32_t response[4];
    (void) memcpy((void *) response, (void *) data, size);
    uint32_t msg_id = response[MU_PACKET_BYTE_ID];

    printk("Message received!\n");

    if (IMP_REQUEST_ISP_PROCESSING == msg_id)
    {
        printk("Message is processing request!\n");
        if (true == CM_isModeTransitonActive())
        {
            /* We ignore any new requests while we are switching modes. */
            response[MU_PACKET_BYTE_DATA2]   = IMP_FRAME_DONE_ERROR_STREAM;
            response[MU_PACKET_BYTE_ID]      = IMP_FRAME_DONE;
            report_error = true;
        }
        else
        {
            if (true == CM_increaseRequests(channel - 1U))
            {
                TS_resetMeasurement(frame_index);
                TS_startElapsedMeasurement(frame_index, channel);
                /* We keep the message as is and extend it with channel and frame index */
                response[MU_PACKET_BYTE_DATA2] = ((uint32_t) channel) | (uint32_t)(frame_index << 8U);
                struct request req = {
                    channel,
                    frame_index,
                    (((uint64_t) response[MU_PACKET_BYTE_DATA1]) << 32U) | ((uint64_t) response[MU_PACKET_BYTE_DATA0]),
                };
                frame_index++;
                frame_index %= MEASUREMENTS_COUNT;

                if (0 != EH_queueRequestSynced((void *) &req))
                {
                    response[MU_PACKET_BYTE_ID]    = IMP_ERROR;
                    response[MU_PACKET_BYTE_DATA0] = IMP_ERROR_SYSTEM;
                    response[MU_PACKET_BYTE_DATA1] = IMP_SYSTEM_REQUEST_QUEUE_FULL;
                    response[MU_PACKET_BYTE_DATA2] = 0U;
                    report_error = true;
                }

                if (0 != EB_publishEvent((struct event *) response))
                {
                    printk("Publishing message failed!\n");
                    response[MU_PACKET_BYTE_ID]    = IMP_ERROR;
                    response[MU_PACKET_BYTE_DATA0] = IMP_ERROR_SYSTEM;
                    response[MU_PACKET_BYTE_DATA1] = IMP_SYSTEM_EVENT_QUEUE_FULL;
                    response[MU_PACKET_BYTE_DATA2] = 0U;
                    report_error = true;
                }
            }
            else
            {
                /* There are already 2 requests from this client in the queue, report an error
                We keep the context address (byte 0 & 1), but rewrite the ID and the error. */
                response[MU_PACKET_BYTE_ID]    = IMP_FRAME_DONE;
                response[MU_PACKET_BYTE_DATA2] = IMP_FRAME_DONE_ERROR_REJECT;
                report_error = true;
            }
        }
    }
    else if (msg_id < EI_EVENT_ID_MAX)
    {
        /* Forward the message to the event handler. Originally the message
        was dedicated only for MU0, but know we allow all clients to respond, thus
        we need to add information about the MU, so the event handler knows,
        to which MU to respond. */
        response[MU_PACKET_BYTE_DATA2] = channel;
        if (0 != EB_publishEvent((struct event *) response))
        {
            response[MU_PACKET_BYTE_ID]    = IMP_ERROR;
            response[MU_PACKET_BYTE_DATA0] = IMP_ERROR_SYSTEM;
            response[MU_PACKET_BYTE_DATA1] = IMP_SYSTEM_EVENT_QUEUE_FULL;
            response[MU_PACKET_BYTE_DATA2] = 0U;
            report_error = true;
        }
    }
    else
    {
        /* We have received an unknown ID, report it back as an error. */
        response[MU_PACKET_BYTE_ID]      = IMP_ERROR;
        response[MU_PACKET_BYTE_DATA0]   = IMP_ERROR_CMD;
        response[MU_PACKET_BYTE_DATA1]   = msg_id;
        response[MU_PACKET_BYTE_DATA2]   = 0U;
        report_error = true;
    }

    if (true == report_error)
    {
        (void) COMM_sendMessage(channel, (const char *) response, sizeof (response));
    }

    return 0;
}

int COMM_sendMessageFromIRQ(uint32_t channel, const char * data, size_t size)
{
    /* TODO handle size... */
#if 0
    (void) size;
    if (MUP_isTxBufferEmpty(channel))
    {
        MUP_sendMessage(channel, (uint32_t *) data, (size_t) MU_PACKET_BYTE_SIZE);
    }
    else
    {
        uint32_t retval = taskENTER_CRITICAL_FROM_ISR();
        if (false == MQ_enqueueMessage(&g_message_fifo, channel, data))
        {
            /* We are not able to store further messages! The MU's are stuck.
            Report an error! */
            while (false == MUP_isTxBufferEmpty(MASTER_ENTITY_CHANNEL))
            {
                __NOP();
            }

            uint32_t err_msg[MU_PACKET_BYTE_SIZE] = {0U, IMP_SYSTEM_MESSAGE_QUEUE_FULL, IMP_ERROR_SYSTEM, IMP_ERROR};
            MUP_sendMessage(MASTER_ENTITY_CHANNEL, err_msg, (size_t) MU_PACKET_BYTE_SIZE);
        }
        taskEXIT_CRITICAL_FROM_ISR(retval);
    }

    GetIspEvent_t NewIspDrvEvent =
    {
        .mId = ((uint32_t *) data)[3],
        .mData.mFrameDone.mErr = ((uint32_t *) data)[0],
        .mData.mFrameDone.mTaskAddr = ((((uint64_t) ((uint32_t *) data)[1]) << 32U) | (uint64_t) ((uint32_t *) data)[2]),
    };

    DevDataPipe_t* pDevData = gIspDevs[channel + ISPDEV_MU1].mDevData;
    if (pDevData == NULL)
    {
        return -1;
    }

    if (SFifo_Push(&pDevData->mEventsForIspDrv, &NewIspDrvEvent))
    {
        // pr_warn(ISP_CLASS_NAME ": ScheduleTask -> SFifo_Push failed. %s\n", apIspDev->mName);
        pr_warn(ISP_CLASS_NAME ": ScheduleTask -> SFifo_Push failed. %s\n", "Vojta update");
        return -1;
    }

    pr_info(ISP_CLASS_NAME ": ScheduleTask -> event added\n");

    wake_up_interruptible(&pDevData->mEventQueue);
#endif

    return 0;
}

int COMM_sendMessage(uint32_t channel, const char * data, size_t size)
{
    if (size < 16)
    {
        // return -EINVAL;
        return -1;
    }

#if 0
    if (MUP_isTxBufferEmpty(channel))
    {
        MUP_sendMessage(channel, (uint32_t *) data, (size_t) MU_PACKET_BYTE_SIZE);
    }
    else
    {
        taskENTER_CRITICAL();
        if (false == MQ_enqueueMessage(&g_message_fifo, channel, data))
        {
            /* We are not able to store further messages! The MU's are stuck.
            Report an error! */
            while (false == MUP_isTxBufferEmpty(MASTER_ENTITY_CHANNEL))
            {
                __NOP();
            }

            uint32_t err_msg[MU_PACKET_BYTE_SIZE] = {0U, IMP_SYSTEM_MESSAGE_QUEUE_FULL, IMP_ERROR_SYSTEM, IMP_ERROR};
            MUP_sendMessage(MASTER_ENTITY_CHANNEL, err_msg, (size_t) MU_PACKET_BYTE_SIZE);
        }
        taskEXIT_CRITICAL();
    }
#endif
    uint32_t id = ((uint32_t *) data)[MU_PACKET_BYTE_ID];
    // pr_info("imx95_isp" ": COMM_sendMessage -> event data2: %lu\n", (unsigned long) ((uint32_t *) data)[MU_PACKET_BYTE_DATA2]);
    // pr_info("imx95_isp" ": COMM_sendMessage -> event data1: %lu\n", (unsigned long) ((uint32_t *) data)[MU_PACKET_BYTE_DATA1]);
    // pr_info("imx95_isp" ": COMM_sendMessage -> event data0: %lu\n", (unsigned long) ((uint32_t *) data)[MU_PACKET_BYTE_DATA0]);
    // pr_info("imx95_isp" ": COMM_sendMessage -> event id: %lu\n",    (unsigned long) id);

    GetIspEvent_t NewIspDrvEvent;

    switch (id)
    {
        case IMP_ERROR:
            NewIspDrvEvent.mId = ISP_EVT_ERROR;
            NewIspDrvEvent.mData.mError.mErrId = ISP_ERR_ISM;
            NewIspDrvEvent.mData.mError.mParam = data[MU_PACKET_BYTE_DATA2];
            break;

        case IMP_FRAME_DONE:
            NewIspDrvEvent.mId = ISP_EVT_FRAME_DONE;
            NewIspDrvEvent.mData.mFrameDone.mErr = ((uint32_t *) data)[MU_PACKET_BYTE_DATA2];
            NewIspDrvEvent.mData.mFrameDone.mTaskAddr = ((((uint64_t) ((uint32_t *) data)[MU_PACKET_BYTE_DATA1]) << 32U) | (uint64_t) ((uint32_t *) data)[MU_PACKET_BYTE_DATA0]);
            break;

        default:
            NewIspDrvEvent.mId = ISP_EVT_ERROR;
            NewIspDrvEvent.mData.mError.mErrId = ISP_ERR_KO_MODULE;
            NewIspDrvEvent.mData.mError.mParam = 1;

            pr_warn("imx95_isp" ": COMM_sendMessage -> unknown ISM msg id: %lu\n", (unsigned long) id);
            break;
    }


    /* Unfortunately the ISM works with MU protocol, but kernel driver has its
    own interpretation. So we need to convert the channel to what the kernel
    driver understands. */
    channel += ISPDEV_MU1;
    DevDataPipe_t* pDevData = gIspDevs[channel].mDevData;
    if (pDevData == NULL)
    {
        printk("Sending message[ERROR]: device data is NULL\n");
        return -1;
    }

    if (SFifo_Push(&pDevData->mEventsForIspDrv, &NewIspDrvEvent))
    {
        // pr_warn("imx95_isp" ": ScheduleTask -> SFifo_Push failed. %s\n", apIspDev->mName);
        pr_warn("imx95_isp" ": ScheduleTask -> SFifo_Push failed. %s\n", "Vojta update");
        return -1;
    }
    else
    {
        pr_info("imx95_isp" ": ScheduleTask -> event added %d\n", NewIspDrvEvent.mId);
    }

    wake_up_interruptible(&pDevData->mEventQueue);

    return 0;
}
