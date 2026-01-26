/*
 * Copyright 2025-2026 NXP
 * SPDX-License-Identifier: BSD-3-Clause
 */

// #include <stdbool.h>

#include "ismanager.h"
#include "evtbroker.h"
#include "ctx_mngr.h"
#include "ehandlers.h"
#include "imp_definition.h"
#include "timestamps.h"

int ISM_init(
    ISP_TypeDef *       isp,
    EDMA_TypeDef *      dma,
    EDMA_TCD_TypeDef *  edma_descriptors,
    uint8_t *           measurement_buffer,
    size_t              buffer_size,
    response_function   responseHandler
)
{
    int retval = 0;
    if (0 != (retval = EH_init(MAX_CAMERA_CHANNELS, responseHandler)))
    {
        DEBUG_PRINT("EH_init failed!\n");
        retval = -1;
        goto end;
    }

    if (0 != (retval = EB_init(responseHandler)))
    {
        DEBUG_PRINT("EB_init failed!\n");
        retval = -1;
        goto eb_init;
    }

    (void) EB_registerEvent((uint32_t) EI_SOFTWARE_RESET,                  NULL);
    (void) EB_registerEvent((uint32_t) EI_GET_IDLE_PERCENTAGE,             NULL);
    (void) EB_registerEvent((uint32_t) EI_GET_SW_VERSION,                  onGetSwVersion);
    (void) EB_registerEvent((uint32_t) EI_RESET_STREAM,                    NULL);
    (void) EB_registerEvent((uint32_t) EI_START_STREAMING,                 onStartStreamingRequest);
    (void) EB_registerEvent((uint32_t) EI_STOP_STREAMING,                  onStopStreamingRequest);
    (void) EB_registerEvent((uint32_t) EI_READ_ADDRESS_LOCATION,           NULL);
    (void) EB_registerEvent((uint32_t) EI_WRITE_ADDRESS_LOCATION,          NULL);
    (void) EB_registerEvent((uint32_t) EI_DMA_DONE,                        onDmaDone);
    (void) EB_registerEvent((uint32_t) EI_PROCESSING_REQUEST,              onProcessingRequest);
    (void) EB_registerEvent((uint32_t) EI_DMA_ERROR,                       onDmaError);
    (void) EB_registerEvent((uint32_t) EI_ISP_PIPELINE_STARTED,            onIspPipelineStarted);
    (void) EB_registerEvent((uint32_t) EI_ISP_STATISTICS_DONE,             onStatisticsDone);
    (void) EB_registerEvent((uint32_t) EI_ISP_FRAME_DONE,                  onFrameDone);

    if (0 != (retval = CM_init(isp, dma, edma_descriptors)))
    {
        DEBUG_PRINT("CM_init failed!\n");
        retval = -1;
        goto cm_init;
    }

    if (0 == (retval = TS_init(measurement_buffer, buffer_size)))
    {
        goto end;
    }
    DEBUG_PRINT("TS_init failed!\n");
    retval = -1;

ts_init:
    CM_deinit();
cm_init:
    EB_deinit();
eb_init:
    EH_deinit();
end:
    return retval;
}

int ISM_deinit(void)
{
    DEBUG_PRINT("Invoking ISM deinit\n");
    CM_deinit();
    EH_deinit();
    EB_deinit();
    return 0;
}

int ISM_changeISPMode(uint8_t channel, enum isp_mode mode)
{
    int retval      = 0;

    struct event ev = {0};
    ev.data0        = channel;

    if (mode == MEMORY_TO_MEMORY)
    {
        ev.id = IMP_STOP_STREAMING;
    }
    else
    {
        ev.id = IMP_START_STREAMING;
    }

    if (0 != EB_publishEvent(&ev))
    {
        retval = IMP_SYSTEM_EVENT_QUEUE_FULL;
    }

    return retval;
}

int ISM_changeISPModeFromISR(uint8_t channel, enum isp_mode mode)
{
    int retval      = 0;

    struct event ev = {0};
    ev.data0        = channel;

    if (mode == MEMORY_TO_MEMORY)
    {
        ev.id = IMP_STOP_STREAMING;
    }
    else
    {
        ev.id = IMP_START_STREAMING;
    }

    if (0 != EB_publishEventFromISR(&ev))
    {
        retval = IMP_SYSTEM_REQUEST_QUEUE_FULL;
    }

    return retval;
}

int ISM_requestISPProcessing(uint8_t channel, uint64_t context_address)
{
    static uint32_t frame_index = 0U;
    int retval                  = 0;

    if (true == CM_isModeTransitonActive())
    {
        /* We ignore any new requests while we are switching modes. */
        retval = IMP_FRAME_DONE_ERROR_STREAM;
    }
    else
    {
        if (true == CM_increaseRequests(channel - 1U))
        {
            TS_resetMeasurement(frame_index);
            TS_startElapsedMeasurement(frame_index, channel);
            /* We keep the message as is and extend it with channel and frame index */
            channel |= (uint32_t)(frame_index << 8U);

            struct event ev;
            ev.data2 = channel;
            ev.data1 = (uint32_t) (context_address >> 32U);
            ev.data0 = (uint32_t)  context_address;
            ev.id    = IMP_REQUEST_ISP_PROCESSING;

            struct request req = {
                channel,
                frame_index,
                context_address,
            };
            frame_index++;
            frame_index %= MEASUREMENTS_COUNT;

            /* TODO We might remove storing the request into queue and postope it up
            to onProcessingRequest, but that would require to rework the logic
            and check, whether we haven't broken the logic elsewhere... */
            if (0 != EH_queueRequestSynced((void *) &req))
            {
                retval = IMP_SYSTEM_REQUEST_QUEUE_FULL;
            }

            if (0 != EB_publishEvent(&ev))
            {
                retval = IMP_SYSTEM_EVENT_QUEUE_FULL;
            }
        }
        else
        {
            /* There are already 2 requests from this client in the queue, report an error
            We keep the context address (byte 0 & 1), but rewrite the ID and the error. */
            retval = IMP_FRAME_DONE_ERROR_REJECT;
        }
    }
    return retval;
}

int ISM_requestISPProcessingFromISR(uint8_t channel, uint64_t address)
{
    static uint32_t frame_index = 0U;
    int retval                  = 0;

    if (true == CM_isModeTransitonActive())
    {
        /* We ignore any new requests while we are switching modes. */
        retval = IMP_FRAME_DONE_ERROR_STREAM;
    }
    else
    {
        if (true == CM_increaseRequestsFromISR(channel - 1U))
        {
            TS_resetMeasurement(frame_index);
            TS_startElapsedMeasurement(frame_index, channel);
            /* We keep the message as is and extend it with channel and frame index */
            channel |= (uint32_t)(frame_index << 8U);

            struct event ev;
            ev.data2 = channel;
            ev.data1 = (uint32_t) (address >> 32U);
            ev.data0 = (uint32_t)  address;
            ev.id    = IMP_REQUEST_ISP_PROCESSING;

            struct request req = {
                channel,
                frame_index,
                address,
            };
            frame_index++;
            frame_index %= MEASUREMENTS_COUNT;

            /* TODO We might remove storing the request into queue and postope it up
            to onProcessingRequest, but that would require to rework the logic
            and check, whether we haven't broken the logic elsewhere... */
            if (0 != EH_queueRequestSyncedFromISR((void *) &req))
            {
                retval = IMP_SYSTEM_REQUEST_QUEUE_FULL;
            }

            if (0 != EB_publishEventFromISR(&ev))
            {
                retval = IMP_SYSTEM_EVENT_QUEUE_FULL;
            }
        }
        else
        {
            /* There are already 2 requests from this client in the queue, report an error
            We keep the context address (byte 0 & 1), but rewrite the ID and the error. */
            retval = IMP_FRAME_DONE_ERROR_REJECT;
        }
    }

    return retval;
}
