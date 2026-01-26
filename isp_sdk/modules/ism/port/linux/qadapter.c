/*
 * Copyright 2022, 2026 NXP
 * SPDX-License-Identifier: BSD-3-Clause
 */

/**
 * @file qadapter.c
 * @brief Linux implementation of qadapter API.
 */

#include <linux/kfifo.h>
#include <linux/slab.h>
#include <linux/errno.h>

#include "qadapter.h"

typedef struct q_t * QueueHandle_t;

struct q_t
{
    /**
     * Linux kernel fifo instance
     */
    struct kfifo kf;

    /**
     * Size of each element we store into queue
     */
    size_t item_size;

    /**
     * Queue synchronization primitive
     */
    spinlock_t lock;

};


int Q_create(QueueHandle_t * queue, size_t queue_length, size_t item_size)
{
    int retval = 0;
    * queue = (QueueHandle_t) kmalloc(sizeof(struct q_t), GFP_KERNEL);

    if (NULL == *queue)
    {
        retval = -ENOMEM;
        goto end;
    }

    if (0 == (retval = kfifo_alloc(&((*queue)->kf), queue_length * item_size, GFP_KERNEL)))
    {
        (*queue)->item_size = item_size;
        spin_lock_init(&(*queue)->lock);
    }
    else
    {
        kfree(*queue);
    }

end:
    return retval;
}

int Q_destroy(QueueHandle_t * queue)
{
    if (NULL == queue)
    {
        return -EINVAL;
    }

    kfifo_free(&((*queue)->kf));
    kfree(*queue);
    *queue = NULL;
    return 0;
}

void Q_resetSynced(QueueHandle_t queue)
{
    spin_lock(&(queue->lock));
    kfifo_reset(&queue->kf);
    spin_unlock(&queue->lock);
}

int Q_sendSyncedFromISR(QueueHandle_t queue, const void * item)
{
    int ret;
    ret = (kfifo_in_spinlocked(&queue->kf, item, queue->item_size, &queue->lock) == queue->item_size) ? 0 : -1;
    return ret;
}

int Q_sendSynced(QueueHandle_t queue, const void * item, const struct timespec * ts)
{
    (void) ts;
    int ret;
    ret = (kfifo_in_spinlocked(&queue->kf, item, queue->item_size, &queue->lock) == queue->item_size) ? 0 : -1;

    return ret;
}

int Q_receive(QueueHandle_t queue, void * const item, const struct timespec * ts)
{
    (void) ts;
    int ret;
    ret = (kfifo_out(&queue->kf, item, queue->item_size) == queue->item_size) ? 0 : -1;
    return ret;
}
