/*
 * Copyright (c) 2001-2003 Swedish Institute of Computer Science.
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without modification,
 * are permitted provided that the following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright notice,
 *    this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright notice,
 *    this list of conditions and the following disclaimer in the documentation
 *    and/or other materials provided with the distribution.
 * 3. The name of the author may not be used to endorse or promote products
 *    derived from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE AUTHOR ``AS IS'' AND ANY EXPRESS OR IMPLIED
 * WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF
 * MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT
 * SHALL THE AUTHOR BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT
 * OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING
 * IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY
 * OF SUCH DAMAGE.
 *
 * This file is part of the lwIP TCP/IP stack.
 *
 * Author: Adam Dunkels <adam@sics.se>
 *
 */

#include "lwip/sys.h"
#include "lwip/stats.h"
#include "lwip/errno.h"

#if LWIP_SOCKET && defined(LWIP_PROVIDE_ERRNO) && !defined(errno)
/* The lwIP Socket API uses POSIX errors absent from ArmCC MicroLIB. */
int errno;
#endif

static portTickType timeoutTicks(u32_t timeout)
{
    if (timeout == 0U) {
        return portMAX_DELAY;
    }

    /* Round nonzero millisecond waits up to the next tick. */
    return (portTickType)(timeout / portTICK_RATE_MS + (timeout % portTICK_RATE_MS != 0U));
}

void sys_init(void)
{
}

u32_t sys_now(void)
{
    return (u32_t)xTaskGetTickCount() * portTICK_RATE_MS;
}

u32_t sys_jiffies(void)
{
    return (u32_t)xTaskGetTickCount();
}

sys_thread_t sys_thread_new(const char *name, lwip_thread_fn thread, void *arg,
                            int stacksize, int prio)
{
    xTaskHandle task = NULL;
    portBASE_TYPE result;

    result = xTaskCreate(thread, (const signed portCHAR *)name,
                         (unsigned short)stacksize, arg, (unsigned portBASE_TYPE)prio, &task);
    LWIP_ASSERT("sys_thread_new: xTaskCreate failed", result == pdPASS);
    return task;
}

err_t sys_mbox_new(sys_mbox_t *mbox, int size)
{
    *mbox = xQueueCreate((unsigned portBASE_TYPE)size, sizeof(void *));
    if (*mbox == SYS_MBOX_NULL) {
        SYS_STATS_INC(mbox.err);
        return ERR_MEM;
    }
    SYS_STATS_INC_USED(mbox);
    return ERR_OK;
}

void sys_mbox_free(sys_mbox_t *mbox)
{
    LWIP_ASSERT("sys_mbox_free: messages pending", uxQueueMessagesWaiting(*mbox) == 0U);
    vQueueDelete(*mbox);
    sys_mbox_set_invalid(mbox);
    SYS_STATS_DEC(mbox.used);
}

void sys_mbox_post(sys_mbox_t *mbox, void *msg)
{
    while (xQueueSendToBack(*mbox, &msg, portMAX_DELAY) != pdPASS) {
    }
}

err_t sys_mbox_trypost(sys_mbox_t *mbox, void *msg)
{
    if (xQueueSendToBack(*mbox, &msg, 0) == pdPASS) {
        return ERR_OK;
    }
    SYS_STATS_INC(mbox.err);
    return ERR_MEM;
}

err_t sys_mbox_trypost_fromisr(sys_mbox_t *mbox, void *msg)
{
    portBASE_TYPE wake = pdFALSE;

    if (xQueueSendToBackFromISR(*mbox, &msg, &wake) != pdPASS) {
        SYS_STATS_INC(mbox.err);
        return ERR_MEM;
    }
    portEND_SWITCHING_ISR(wake);
    return ERR_OK;
}

u32_t sys_arch_mbox_tryfetch(sys_mbox_t *mbox, void **msg)
{
    void *discard;

    if (msg == NULL) {
        msg = &discard;
    }
    if (xQueueReceive(*mbox, msg, 0) != pdTRUE) {
        *msg = NULL;
        return SYS_MBOX_EMPTY;
    }
    return 0U;
}

u32_t sys_arch_mbox_fetch(sys_mbox_t *mbox, void **msg, u32_t timeout)
{
    void *discard;
    u32_t start = sys_now();

    if (msg == NULL) {
        msg = &discard;
    }
    do {
        if (xQueueReceive(*mbox, msg, timeoutTicks(timeout)) == pdTRUE) {
            return sys_now() - start;
        }
    } while (timeout == 0U);
    *msg = NULL;
    return SYS_ARCH_TIMEOUT;
}

err_t sys_sem_new(sys_sem_t *sem, u8_t count)
{
    vSemaphoreCreateBinary(*sem);
    if (*sem == SYS_SEM_NULL) {
        SYS_STATS_INC(sem.err);
        return ERR_MEM;
    }
    if (count == 0U) {
        (void)xSemaphoreTake(*sem, 0);
    }
    SYS_STATS_INC_USED(sem);
    return ERR_OK;
}

void sys_sem_free(sys_sem_t *sem)
{
    vSemaphoreDelete(*sem);
    sys_sem_set_invalid(sem);
    SYS_STATS_DEC(sem.used);
}

void sys_sem_signal(sys_sem_t *sem)
{
    (void)xSemaphoreGive(*sem);
}

u32_t sys_arch_sem_wait(sys_sem_t *sem, u32_t timeout)
{
    u32_t start = sys_now();

    do {
        if (xSemaphoreTake(*sem, timeoutTicks(timeout)) == pdTRUE) {
            return sys_now() - start;
        }
    } while (timeout == 0U);
    return SYS_ARCH_TIMEOUT;
}

err_t sys_mutex_new(sys_mutex_t *mutex)
{
    *mutex = xSemaphoreCreateMutex();
    if (*mutex == SYS_SEM_NULL) {
        SYS_STATS_INC(mutex.err);
        return ERR_MEM;
    }
    SYS_STATS_INC_USED(mutex);
    return ERR_OK;
}

void sys_mutex_free(sys_mutex_t *mutex)
{
    vSemaphoreDelete(*mutex);
    sys_mutex_set_invalid(mutex);
    SYS_STATS_DEC(mutex.used);
}

void sys_mutex_lock(sys_mutex_t *mutex)
{
    (void)sys_arch_sem_wait(mutex, 0);
}

void sys_mutex_unlock(sys_mutex_t *mutex)
{
    (void)xSemaphoreGive(*mutex);
}

sys_prot_t sys_arch_protect(void)
{
    return (sys_prot_t)portSET_INTERRUPT_MASK_FROM_ISR();
}

void sys_arch_unprotect(sys_prot_t level)
{
    portCLEAR_INTERRUPT_MASK_FROM_ISR((unsigned long)level);
}
