#include <stdio.h>
#include "FreeRTOS.h"
#include "task.h"

#define IDX     3
#define NTASKS  3
#define BURST_N 3
#define V1      1
#define V2      0
#define NI      (10 * NTASKS + IDX)

typedef struct {
    char name[12];
    uint32_t iter;
    uint32_t checksum;
    uint32_t delayTicksOrCycles;
    uint32_t seed;
    char line[BURST_N][64];
    uint8_t bcnt;
} task_context_t;

typedef enum { MODE_DELAY = 0, MODE_BUSY = 1 } run_mode_t;

typedef struct {
    run_mode_t mode;
    uint8_t burstMode;
    uint32_t baseCycles;
    uint16_t step;
} profile_t;

uint8_t crc8(const void *data, int len)
{
    const uint8_t *p = data;
    uint8_t crc = 0xFF;
    while (len--) {
        crc ^= *p++;
        for (int i = 0; i < 8; i++)
            crc = (crc & 0x80) ? (crc << 1) ^ 0x1D : crc << 1;
    }
    return crc ^ 0xFF;
}

void busy_loop(uint32_t cycles)
{
    for (volatile uint32_t i = 0; i < cycles; i++);
}

void burst_flush(void)
{
    task_context_t *ctx = pvTaskGetThreadLocalStoragePointer(NULL, V1);

    taskENTER_CRITICAL();
    for (int i = 0; i < ctx->bcnt; i++)
        printf("%s\n", ctx->line[i]);
    fflush(stdout);
    taskEXIT_CRITICAL();
    ctx->bcnt = 0;
}

void burst_log(void)
{
    task_context_t *ctx = pvTaskGetThreadLocalStoragePointer(NULL, V1);
    profile_t *prof = pvTaskGetThreadLocalStoragePointer(NULL, V2);

    snprintf(ctx->line[ctx->bcnt++], 64, "[Task %s] Tick:%u Iter:%u Sum:0x%08X",
             ctx->name, (unsigned)xTaskGetTickCount(),
             (unsigned)ctx->iter, (unsigned)ctx->checksum);
    if (ctx->bcnt >= prof->burstMode)
        burst_flush();
}

void vWorker(void *arg)
{
    int i = (int)(uintptr_t)arg;
    task_context_t *ctx = pvPortMalloc(sizeof(*ctx));
    profile_t *prof = pvPortMalloc(sizeof(*prof));
    configASSERT(ctx && prof);

    *prof = (profile_t){ MODE_BUSY, BURST_N, 19600, 800 };
    *ctx = (task_context_t){ .seed = IDX };
    ctx->delayTicksOrCycles = prof->baseCycles + prof->step * i;
    snprintf(ctx->name, sizeof(ctx->name), "T%02d_%d", IDX, i);

    vTaskSetThreadLocalStoragePointer(NULL, V1, ctx);
    vTaskSetThreadLocalStoragePointer(NULL, V2, prof);

    while (ctx->iter < NI) {
        ctx->iter++;
        uint32_t data[2] = { ctx->iter, ctx->seed };
        ctx->checksum = crc8(data, sizeof(data));
        burst_log();
        busy_loop(ctx->delayTicksOrCycles);
    }

    burst_flush();
    taskENTER_CRITICAL();
    printf("Task finished %d\n", i);
    fflush(stdout);
    taskEXIT_CRITICAL();

    vPortFree(ctx);
    vPortFree(prof);
    vTaskDelete(NULL);
}

void main_blinky(void)
{
    for (int i = 0; i < NTASKS; ++i)
        xTaskCreate(vWorker, "Task", 1024, (void *)(uintptr_t)i, 1, NULL);
    vTaskStartScheduler();
}

void vBlinkyKeyboardInterruptHandler(int key) { (void)key; }
