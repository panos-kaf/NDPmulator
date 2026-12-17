#include "nmpunit_file.h"
#include <linux/init.h>       /* module_init, module_exit */
#include <linux/module.h>     /* version info, MODULE_LICENSE, MODULE_AUTHOR, printk() */
#include <asm/io.h>           /* address translation */

extern char *nmpunit_w, *nmpunit_r;

MODULE_DESCRIPTION("NMPUnit Driver Template");
MODULE_LICENSE("GPL");
MODULE_AUTHOR("Joao Vieira");

/* =============================================================================================== */
static int nmpunit_driver_init(void)
{
    int result = 0;
    printk( KERN_NOTICE "NMPUnit Driver: Initialization started\n" );

    nmpunit_w = ioremap(NMPUNIT_AWRI, NMPUNIT_SWRI);
    nmpunit_r = ioremap(NMPUNIT_AREA, NMPUNIT_SREA);

    result = register_device();
    return result;
}

/* =============================================================================================== */
static void nmpunit_driver_exit(void)
{
    printk( KERN_NOTICE "NMPUnit Driver: Exiting\n" );
    unregister_device();
}

/* =============================================================================================== */
module_init(nmpunit_driver_init);
module_exit(nmpunit_driver_exit);
