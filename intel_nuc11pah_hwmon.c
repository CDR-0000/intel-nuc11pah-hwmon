// SPDX-License-Identifier: GPL-2.0-only
#include <linux/acpi.h>
#include <linux/dmi.h>
#include <linux/hwmon.h>
#include <linux/io.h>
#include <linux/jiffies.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/platform_device.h>

struct nuc_data {
 void __iomem *base;
 struct mutex lock;
 unsigned long updated;
 bool valid;
 u8 temp;
 u16 rpm;
};

static int nuc_refresh(struct nuc_data *d)
{
 u8 hi, lo, again;
 int i;
 if (d->valid && time_before(jiffies, d->updated + HZ))
  return 0;
 d->valid = false;
 for (i = 0; i < 5; i++) {
  hi = readb(d->base + 0x1d);
  lo = readb(d->base + 0x1e);
  again = readb(d->base + 0x1d);
  if (hi == again) {
   d->rpm = ((u16)hi << 8) | lo;
   d->temp = readb(d->base + 0x0e);
   d->updated = jiffies;
   d->valid = true;
   return 0;
  }
 }
 return -EAGAIN;
}

static umode_t nuc_visible(const void *data, enum hwmon_sensor_types type,
                          u32 attr, int channel)
{
 return 0444;
}

static int nuc_read(struct device *dev, enum hwmon_sensor_types type,
                    u32 attr, int channel, long *val)
{
 struct nuc_data *d = dev_get_drvdata(dev);
 int ret;
 mutex_lock(&d->lock);
 ret = nuc_refresh(d);
 if (!ret) {
  if (type == hwmon_fan && attr == hwmon_fan_input) {
   if (d->rpm == 0xffff)
    ret = -ENODATA;
   else
    *val = d->rpm;
  } else if (type == hwmon_temp && attr == hwmon_temp_input) {
   if (d->temp == 0xff)
    ret = -ENODATA;
   else
    *val = (long)d->temp * 1000;
  } else {
   ret = -EOPNOTSUPP;
  }
 }
 mutex_unlock(&d->lock);
 return ret;
}

static int nuc_label(struct device *dev, enum hwmon_sensor_types type,
                     u32 attr, int channel, const char **str)
{
 if (type == hwmon_fan && attr == hwmon_fan_label)
  *str = "CPU Fan";
 else if (type == hwmon_temp && attr == hwmon_temp_label)
  *str = "EC Temperature";
 else
  return -EOPNOTSUPP;
 return 0;
}

static const struct hwmon_ops nuc_ops = {
 .is_visible = nuc_visible,
 .read = nuc_read,
 .read_string = nuc_label,
};
static const struct hwmon_channel_info * const nuc_info[] = {
 HWMON_CHANNEL_INFO(fan, HWMON_F_INPUT | HWMON_F_LABEL),
 HWMON_CHANNEL_INFO(temp, HWMON_T_INPUT | HWMON_T_LABEL),
 NULL
};
static const struct hwmon_chip_info nuc_chip = {
 .ops = &nuc_ops,
 .info = nuc_info,
};

static int nuc_probe(struct platform_device *pdev)
{
 struct device *dev = &pdev->dev;
 struct resource *res;
 struct nuc_data *d;
 struct device *hwmon;
 if (!dmi_match(DMI_BOARD_NAME, "NUC11PABi5"))
  return -ENODEV;
 res = platform_get_resource(pdev, IORESOURCE_MEM, 0);
 if (!res || res->start != 0xfe410400 || resource_size(res) != 0x100)
  return -ENODEV;
 d = devm_kzalloc(dev, sizeof(*d), GFP_KERNEL);
 if (!d)
  return -ENOMEM;
 d->base = devm_ioremap_resource(dev, res);
 if (IS_ERR(d->base))
  return PTR_ERR(d->base);
 mutex_init(&d->lock);
 hwmon = devm_hwmon_device_register_with_info(dev, "nuc11pah", d,
                                              &nuc_chip, NULL);
 return PTR_ERR_OR_ZERO(hwmon);
}
static const struct acpi_device_id nuc_ids[] = {
 { "INTC1036", 0 }, { }
};
MODULE_DEVICE_TABLE(acpi, nuc_ids);
static struct platform_driver nuc_driver = {
 .probe = nuc_probe,
 .driver = { .name = "intel_nuc11pah_hwmon", .acpi_match_table = nuc_ids },
};
module_platform_driver(nuc_driver);
MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Read-only Intel NUC11 Panther Canyon hardware monitoring");
MODULE_VERSION("0.1.0");
