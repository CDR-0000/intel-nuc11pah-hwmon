# intel-nuc11pah-hwmon

Experimental read-only Linux hwmon driver for Intel NUC 11 Panther Canyon.

## Compatibility and status

Diagnostic readings were tested on NUC11PAHi5 (board NUC11PABi5, BIOS PATGL357.0059). Version 0.1.0 is compile-tested on Linux 6.12.107 and runtime-tested on Ubuntu Server with Linux 7.0.0-44-generic. Native hwmon integration, lm-sensors, DKMS installation, Secure Boot signing, repeated module loading and unloading, and automatic loading after reboot have been verified. Other boards are deliberately rejected. The firmware retains fan control. No PWM control is provided.

## Build and test

Install matching kernel headers, make and a C compiler. On Ubuntu: `sudo apt install build-essential linux-headers-$(uname -r) dkms lm-sensors mokutil`.

Run `make`. If Secure Boot is enabled, sign the module with your enrolled local key before loading. Unload any experimental driver claiming INTC1036 first. Run `sudo insmod ./intel_nuc11pah_hwmon.ko`, then `sensors`. Remove with `sudo rmmod intel_nuc11pah_hwmon`.

## DKMS installation

From this directory:

```sh
sudo install -d /usr/src/intel-nuc11pah-hwmon-0.1.0
sudo install -m 644 intel_nuc11pah_hwmon.c Makefile dkms.conf /usr/src/intel-nuc11pah-hwmon-0.1.0/
sudo dkms add -m intel-nuc11pah-hwmon -v 0.1.0
sudo dkms install -m intel-nuc11pah-hwmon -v 0.1.0
sudo modprobe intel_nuc11pah_hwmon
```

DKMS signing depends on distribution configuration. Verify the signer with `modinfo -F signer intel_nuc11pah_hwmon` and enroll the corresponding public key if necessary. Never distribute private keys. ACPI module aliases allow automatic loading where normal device coldplug is enabled.

Uninstall: `sudo modprobe -r intel_nuc11pah_hwmon`, then `sudo dkms remove -m intel-nuc11pah-hwmon -v 0.1.0 --all`.

## Register map

ACPI INTC1036 exposes 256 bytes at 0xfe410400 on the tested board. Offset 0x0e is temperature in Celsius (0xff rejected). Offsets 0x1d and 0x1e are the inferred big-endian RPM value (0xffff conservatively rejected). Zero RPM is valid. Diagnostic observations: idle 1527–1532 RPM, load up to 2446 RPM, consistent with approximate BIOS idle readings and audible acceleration. Absolute calibration is not established. The driver uses a one-second cache and high-low-high retry; this reduces torn reads but does not guarantee firmware-level atomicity. Firmware synchronization and read-side effects are undocumented. No explicit hardware writes are performed.

## License

GPL-2.0-only. Original Linux implementation; no proprietary Windows binaries included.
