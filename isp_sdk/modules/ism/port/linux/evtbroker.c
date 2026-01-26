/*
 * Copyright 2025-2026 NXP
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include "evtbroker.h"
#include "qadapter.h"
#include "comm.h"
#include "imp_definition.h"
#include <linux/workqueue.h>
#include <linux/printk.h>


#define MAX_EVENTS              ((uint32_t) 20U)
#define EVENT_QUEUE_LENGTH      ((uint32_t) 20U)
#define EVENT_QUEUE_ITEM_SIZE   ((size_t) sizeof(struct event))

struct pair
{
    /**
     * @brief Event ID.
     * @note  Not used at the moment. The event's are stored into an array by
     * index, thus the ID is not necessary. If the implemenation would use
     * a linked list, this ID would become more important.
     */
    uint32_t        event_id;

    /**
     * @brief Event handler corresponding to event_id ID.
     */
    eventHandler    handler;
};

/**
 * @brief Event broker structure definition.
 */
struct evtbroker
{
    /**
     * @brief Event queue to store all the incoming events.
     * @see EB_publishEvent, EB_publishEventFromISR
     */
    QueueHandle_t event_queue;

    /**
     * @brief Work structure.
     * @details On linux a global thread (workqueue) is used to execute all the
     * work you have using schedule_work function providing the work_struct "wq".
     */
    struct work_struct wq;

    response_function responeHandler;
};

/**
 * @brief Array of event handlers.
 *
 * @details Every event has it's own ID. The event is handled by an event handler
 * registered via EB_registerEvent and invoked by EB_handleEvent when event with
 * corresponding ID is received.
 *
 * @remark The implementation uses a static array for all the handlers, as the
 * number of handlers for our scenario is fixed, the lookup is fast and we don't
 * have to allocate memory dynamically.
 */
static struct pair g_event_handlers[MAX_EVENTS];

/**
 * @brief Handles received work.
 *
 * @details On Linux, we don't need to invoke this function. This is done by
 * invoking the schedule_work and providing the work to process. schedule_work
 * grants to put the work into a global queue and invoking the corresponding
 * function - EB_handleEvent in our case.\n
 * schedule_work is invoked by publising an event via EB_publishEvent /
 * EB_publisEventFromISR.
 */
static void EB_handleEvent(struct work_struct * work);

/* Event broker global structure */
static struct evtbroker g_event_broker;


int EB_init(response_function responseHandler)
{
    /* Initialize the work structure */
    INIT_WORK(&g_event_broker.wq, EB_handleEvent);

    g_event_broker.responeHandler = responseHandler;

    /* Initialize the event queue */
    return Q_create(&g_event_broker.event_queue, EVENT_QUEUE_LENGTH, EVENT_QUEUE_ITEM_SIZE);
}

int EB_deinit(void)
{
    return Q_destroy(&g_event_broker.event_queue);
}

int EB_registerEvent(uint32_t id, eventHandler handler)
{
    if (MAX_EVENTS <= id)
    {
        /* As our implementation is using an array and the events and it's handlers
        are stored at array index positions, we need to make sure the index doesn't
        exceed the array boundaries. */
        return -1;
    }

    if (NULL != g_event_handlers[id].handler)
    {
        /* An event is already registered there! */
        return -1;
    }

    g_event_handlers[id].handler = handler;
    return 0;
}

int EB_publishEventFromISR(const struct event * ev)
{
    int retval;
    retval = Q_sendSyncedFromISR(g_event_broker.event_queue, (void *) ev);

    /* schedule_work returns false if work was already on the kernel global
    workqueue and true otherwise.
    From this perspective we don't care about the result, as in both cases
    the event will be processed. */
    schedule_work(&g_event_broker.wq);

    return retval;
}

int EB_publishEvent(const struct event * ev)
{
    int retval;
    retval = Q_sendSynced(g_event_broker.event_queue, (void *) ev, NULL);

    /* schedule_work returns false if work was already on the kernel global
    workqueue and true otherwise.
    From this perspective we don't care about the result, as in both cases
    the event will be processed. */
    schedule_work(&g_event_broker.wq);

    return retval;
}

/* NOTE: Unfortunately on Linux this function has no return value, so we need
to react on the failures inside the function instead of returning a negative
error code and leaving it up to the upper layer. */
void EB_handleEvent(struct work_struct * work)
{
    struct event item;
    printk("work queue handler entered!\n");

    int retval;
    while (true)
    {
        retval = Q_receive(g_event_broker.event_queue, (void *) &item, NULL);
        if (retval != 0)
        {
            /* We failed retrieving message from queue, this might indicate it's
            empty! From that perspective we just terminate the loop and exit. */
            break;
        }

        printk("Handling item ID: %#02x\n", item.id);

        if (NULL != g_event_handlers[item.id].handler)
        {
            g_event_handlers[item.id].handler(&item);
        }
        else
        {
            /* We have received an invalid ID or the corresponding handler has
            not been registered. In either case this is a system error or bug!*/
            uint32_t data[4U] = {0U, 0U, IMP_ERROR_CMD, IMP_ERROR};
            g_event_broker.responeHandler(MASTER_ENTITY_CHANNEL, (char *) data, sizeof(data));
            // COMM_sendMessage(MASTER_ENTITY_CHANNEL, (char *) data, sizeof(data));
        }
    }
}
