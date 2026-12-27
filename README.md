# bootnextaa64.efi

Tiny freestanding AArch64 UEFI application that sets the UEFI `BootNext`
variable and warm-resets. On the reset the firmware itself launches the chosen
boot entry natively, exactly as if it had been picked from the firmware boot
menu. Nothing is chainloaded, so no EFI Shell, GRUB, slbounce or qebspil is in
the path.

Use case: on the Lenovo IdeaPad 5 2-in-1 (83GH), chainloading
`bootmgfw.efi` from GRUB breaks Fn Lock and tablet/tent mode, while booting
`Windows Boot Manager` directly (Boot0002) works. A GRUB menu entry that runs
this app gives Windows a clean native firmware boot. `BootOrder` is unchanged,
so the boot after that goes back to the first entry (Linux).

## Build

Needs `clang` and `lld` (package `lld` provides `lld-link`). Works the same on
x86_64 (cross) and native arm64, e.g. Ubuntu 26.04 arm64:

    sudo apt install clang lld
    make                          # -> bootnextaa64.efi, default BootNext 0002
    make DEFAULT_BOOTNEXT=0x0013  # different compiled-in default
    make clean

## Usage

The boot entry number is the 4-digit hex ID shown by `efibootmgr`
(`Boot0002` -> `0002`). It can be passed as an argument, with an optional
`0x`/`0X` prefix:

    GRUB:      chainloader /EFI/Boot/bootnextaa64.efi 0002
    EFI Shell: fs0:\EFI\Boot\bootnextaa64.efi 0002

* GRUB's `chainloader` passes only the arguments after the file name, so the
  app sees `0002`.
* The EFI Shell passes the whole command line, so the app sees
  `bootnextaa64.efi 0002`.
* With no argument (or only the image name/path) the compiled-in default
  `0002` is used.
* If an explicit argument is present but is not 1-4 hex digits, the app prints
  `bootnext: invalid boot number '...'` and returns `EFI_INVALID_PARAMETER`
  without resetting.
* If `SetVariable` fails, the app prints
  `bootnext: SetVariable failed (status=0x...)` and returns that status
  without resetting.

On success it prints `bootnext: BootNext=XXXX, resetting...` and does a warm
reset (cold reset as fallback).

## Install + GRUB menu entry

Copy `bootnextaa64.efi` to the EFI system partition, e.g.
`/boot/efi/EFI/Boot/bootnextaa64.efi`.

Add to `/etc/grub.d/40_custom` (adjust the `search` line to the ESP; if GRUB
already has the ESP as root in its normal entries, use the same root as those):

    menuentry "Windows 11 (native boot via BootNext)" {
        insmod part_gpt
        insmod fat
        search --no-floppy --fs-uuid --set=root XXXX-XXXX   # ESP UUID (blkid)
        chainloader /EFI/Boot/bootnextaa64.efi 0002
    }

    menuentry "Windows 11 (native boot, compiled-in default 0002)" {
        insmod part_gpt
        insmod fat
        search --no-floppy --fs-uuid --set=root XXXX-XXXX
        chainloader /EFI/Boot/bootnextaa64.efi
    }

Then `sudo update-grub`.

To test from Linux without GRUB: `sudo efibootmgr -n 0002 && sudo reboot`.

## Notes

* The PE image has no base relocation table, but it needs none: all code and
  data references are PC-relative (`adrp`), so it runs wherever the firmware
  loads it.
* Struct offsets were checked against gnu-efi 3.0.18 headers (AArch64 clang
  record layout) and are enforced by `_Static_assert`s in `bootnext.c`.
  Note: `EFI_LOADED_IMAGE_PROTOCOL.LoadOptionsSize` is at 0x30 and
  `LoadOptions` at 0x38 (0x28 is the `Reserved` field).
