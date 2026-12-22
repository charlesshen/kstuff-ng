
#include <stdint.h>
#include <pthread.h>
#include <unistd.h>
#include <ps5/payload.h>
#include <ps5/klog.h>

#include "../include/r0gdb-bootstrap.h"
#include "fpkg/fpkg_manager.h"
#include "fpkg/a53_transport.h"
#include "fpkg/fpkg_msgbuf_backend.h"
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
        struct fpkg_patch_transport transport;
        a53_transport_make_fpkg(&transport, 1, 0x13600000U);
        transport.quiet_mode = 1;
        if(fpkg_msgbuf_enable(&transport, 0x13600000U,
                              FPKG_TARGET_DEVKIT) != 0)
        {
            klog_printf("kstuff-ng: reentry msgbuf_enable failed\n");
        }
        else
        {
            int rc = fpkg_patch_run_target(&transport, 0x13600000U,
                                            FPKG_TARGET_DEVKIT,
                                            FPKG_PATCH_INSTALL, 1);
            klog_printf("kstuff-ng: reentry patch_run_target rc=%d\n", rc);
        }
        a53_transport_shutdown();
    }
    return 0;
}
