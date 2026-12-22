
#include <stdint.h>
#include <pthread.h>
#include <unistd.h>
#include <ps5/payload.h>
#include <ps5/klog.h>

#include "../include/r0gdb-bootstrap.h"
#include "fpkg/fpkg_manager.h"
#include "fpkg/a53_transport.h"
#include "fpkg/fpkg_msgbuf_layout.h"
#include "shellui_patch.h"

int core_main(void* ds, int a, int b, uintptr_t c, uintptr_t d);

int patch_app_db(void);


int sceKernelSetProcessName(const char *name);

int main(void)
{
    sceKernelSetProcessName("kstuff.elf");
    payload_args_t* args = payload_get_args();
    if(!args)
    {
        klog_printf("kstuff-ng: no payload args\n");
        return 1;
    }
    klog_printf("kstuff-ng: reentry args ok rwpair=%d/%d kpipe=%p\n",
                args->rwpair[0], args->rwpair[1], (void*)args->kpipe_addr);
    const struct a53_transport_options options = {
        .persistent = 1,
        .batch = 1,
        .mixed_io = 0,
        .target = FPKG_TARGET_DEVKIT,
    };
    int trc = a53_transport_initialize(&options);
    klog_printf("kstuff-ng: reentry transport init rc=%d\n", trc);
    if(trc == 0)
    {
        int q = a53_transport_msgbuf_wait_quiet();
        klog_printf("kstuff-ng: reentry wait_quiet rc=%d\n", q);
        if(q == 0)
        {
            uint8_t blob[MSGBUF_WORKER_UPLOAD_SIZE] = {0};
            klog_printf("kstuff-ng: reentry far_write test begin size=0x%x\n",
                        (unsigned)sizeof(blob));
            int frc = a53_transport_msgbuf_far_write(0x13600000U,
                                                      0x88024688ULL,
                                                      blob, sizeof(blob),
                                                      sizeof(blob));
            klog_printf("kstuff-ng: reentry far_write rc=%d\n", frc);
        }
        a53_transport_shutdown();
    }
    return 0;
}
