#include <linux/init.h>
#include <linux/module.h>
#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/proc_fs.h>
#include "aml_wifi_bus.h"
#include "aml_sdio_common.h"
#include "aml_usb_common.h"
#include "aml_pci_common.h"

static unsigned int g_chipid = WIFI_CHIP_W2_USB;
static char *g_aml_chipid_to_str[] = {
    [WIFI_CHIP_W1] = "aml_w1",
    [WIFI_CHIP_W1U] = "aml_w1u",
    [WIFI_CHIP_W1U_USB] = "aml_w1u_usb",
    [WIFI_CHIP_W1U_SDIO] = "aml_w1u_sdio",
    [WIFI_CHIP_W2_USB] = "aml_w2u",
    [WIFI_CHIP_W2_SDIO] = "aml_w2s",
    [WIFI_CHIP_W2_PCIE] = "aml_w2p",
    [WIFI_CHIP_UNKNOWN] = "unknown",
};

struct device *aml_get_wifi_device(unsigned int chipid)
{
    if ((chipid == WIFI_CHIP_W1U) || (chipid == WIFI_CHIP_W2_USB))
    {
        if (g_usb_dev)
            return &g_usb_dev->dev;
    }
    /*
    else if (chipid == WIFI_CHIP_W2_PCIE)
    {
        if (g_pci_dev)
            return &g_pci_dev->dev;
    }
    */
    else if ((chipid == WIFI_CHIP_W1) || (chipid == WIFI_CHIP_W1U_SDIO) || (chipid == WIFI_CHIP_W2_SDIO))
    {
        if (g_sdio_func)
            return &g_sdio_func->dev;
    }

    return NULL;
}

int aml_wifi_send_uevent(unsigned int chipid)
{
    char devpatch[] = "DEVPATH=/module/wifi_comm";
    char modalias[] = "MODALIAS=wifi_comm";
    char modules_name[48] = {0};
    char *envp[WIFI_UEVENT_INFO_MAX + 1];
    int ret;
    struct device *dev = NULL;

    dev = aml_get_wifi_device(chipid);
    if (!dev)
        return EINVAL;

    snprintf(modules_name, sizeof(modules_name), "MODULE_NAME=%s", g_aml_chipid_to_str[g_chipid]);

    envp[WIFI_DEVPATH] = devpatch;
    envp[WIFI_MODALIAS] = modalias;
    envp[WIFI_MODULES_NAME] = modules_name;
    envp[WIFI_UEVENT_INFO_MAX] = NULL;

    ret = kobject_uevent_env(&dev->kobj, KOBJ_CHANGE, envp);
    if (ret)
        pr_info("%s: %s, ret=%d\n", __func__, modules_name, ret);
    return ret;
}

void aml_chipid_set(unsigned int chipid)
{
    if (chipid < WIFI_CHIP_UNKNOWN) {
        g_chipid = chipid;
        aml_wifi_send_uevent(chipid);
    }
}

static ssize_t aml_proc_chipid_read(struct file *file,
                                    char __user *user_buf,
                                    size_t count, loff_t *ppos)
{
    int len = 0;
    char buf[50] = {0};
    ssize_t read;

    len += scnprintf(&buf[len], min_t(size_t, sizeof(buf) - 1, count),
                     "%s\n", g_aml_chipid_to_str[g_chipid]);

    read = simple_read_from_buffer(user_buf, count, ppos, buf, len);

    return read;
}

#if LINUX_VERSION_CODE < KERNEL_VERSION(5, 6, 0)
static const struct file_operations aml_proc_chipid_ops = {
    .owner = THIS_MODULE,
    .read = aml_proc_chipid_read,
};
#else
static const struct proc_ops aml_proc_chipid_ops = {
    .proc_read = aml_proc_chipid_read,
};
#endif

struct proc_dir_entry *g_chipid_dir_entry;

int aml_wifi_bus_insmod(void)
{
    int ret;

#ifdef CONFIG_USB
    ret = aml_wifi_usb_insmod();
    if (ret) {
        printk("aml usb bus insmod fail\n");
    }
#endif
    ret = aml_wifi_sdio_insmod();
    if (ret) {
        printk("aml sdio bus insmod fail\n");
    }
#if 0
    ret = aml_wifi_pci_insmod();
    if (ret) {
        printk("aml pcie bus insmod fail\n");
    }
#endif

    g_chipid_dir_entry = proc_create("aml_chipid", 0444, NULL, &aml_proc_chipid_ops);

    return 0;
}

void aml_wifi_bus_rmmod(void)
{
    if (g_chipid_dir_entry)
        remove_proc_entry("aml_chipid", NULL);

#ifdef CONFIG_USB
    aml_wifi_usb_rmmod();
#endif
    aml_wifi_sdio_rmmod();
//    aml_wifi_pci_rmmod();
    printk("rmmod aml wifi comm");
}
module_init(aml_wifi_bus_insmod);
module_exit(aml_wifi_bus_rmmod);

MODULE_LICENSE("GPL");
