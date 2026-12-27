/*
 * bootnextaa64.efi - tiny freestanding AArch64 UEFI app that sets the
 * UEFI "BootNext" variable and warm-resets, so the firmware itself
 * launches the chosen boot entry natively on the next boot.
 *
 *   bootnextaa64.efi          -> BootNext = DEFAULT_BOOTNEXT (0x0002)
 *   bootnextaa64.efi 0013     -> BootNext = 0x0013
 *
 * Zero external dependencies: only <stdint.h> and <stddef.h> (freestanding).
 * Build: make   (clang --target=aarch64-unknown-windows + lld-link)
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdint.h>
#include <stddef.h>

#ifndef DEFAULT_BOOTNEXT
#define DEFAULT_BOOTNEXT 0x0002
#endif

/* ---------------------------------------------------------------- types */

typedef uint64_t EFI_STATUS;
typedef void    *EFI_HANDLE;
typedef uint16_t CHAR16;

#define EFI_SUCCESS             0
#define EFI_ERROR_BIT           0x8000000000000000ULL
#define EFI_INVALID_PARAMETER   (EFI_ERROR_BIT | 2)
#define EFI_ERROR(s)            (((int64_t)(s)) < 0)

typedef struct {
    uint32_t Data1;
    uint16_t Data2;
    uint16_t Data3;
    uint8_t  Data4[8];
} EFI_GUID;

typedef struct {
    uint64_t Signature;
    uint32_t Revision;
    uint32_t HeaderSize;
    uint32_t CRC32;
    uint32_t Reserved;
} EFI_TABLE_HEADER;

/* Simple Text Output Protocol: only the first two entries matter here. */
typedef struct EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL;
typedef EFI_STATUS (*EFI_TEXT_RESET)(EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *This, uint8_t ExtendedVerification);
typedef EFI_STATUS (*EFI_TEXT_STRING)(EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *This, const CHAR16 *String);
struct EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL {
    EFI_TEXT_RESET  Reset;
    EFI_TEXT_STRING OutputString;
    void *TestString;
    void *QueryMode;
    void *SetMode;
    void *SetAttribute;
    void *ClearScreen;
    void *SetCursorPosition;
    void *EnableCursor;
    void *Mode;
};

/* Boot Services: only HandleProtocol is called. */
typedef EFI_STATUS (*EFI_HANDLE_PROTOCOL)(EFI_HANDLE Handle, EFI_GUID *Protocol, void **Interface);
typedef struct {
    EFI_TABLE_HEADER Hdr;
    void *RaiseTPL;                          /* 0x18 */
    void *RestoreTPL;                        /* 0x20 */
    void *AllocatePages;                     /* 0x28 */
    void *FreePages;                         /* 0x30 */
    void *GetMemoryMap;                      /* 0x38 */
    void *AllocatePool;                      /* 0x40 */
    void *FreePool;                          /* 0x48 */
    void *CreateEvent;                       /* 0x50 */
    void *SetTimer;                          /* 0x58 */
    void *WaitForEvent;                      /* 0x60 */
    void *SignalEvent;                       /* 0x68 */
    void *CloseEvent;                        /* 0x70 */
    void *CheckEvent;                        /* 0x78 */
    void *InstallProtocolInterface;          /* 0x80 */
    void *ReinstallProtocolInterface;        /* 0x88 */
    void *UninstallProtocolInterface;        /* 0x90 */
    EFI_HANDLE_PROTOCOL HandleProtocol;      /* 0x98 */
    void *Reserved;                          /* 0xA0 */
    void *RegisterProtocolNotify;            /* 0xA8 */
    void *LocateHandle;                      /* 0xB0 */
    void *LocateDevicePath;                  /* 0xB8 */
    void *InstallConfigurationTable;         /* 0xC0 */
    void *LoadImage;                         /* 0xC8 */
    void *StartImage;                        /* 0xD0 */
    void *Exit;                              /* 0xD8 */
    void *UnloadImage;                       /* 0xE0 */
    void *ExitBootServices;                  /* 0xE8 */
    void *GetNextMonotonicCount;             /* 0xF0 */
    void *Stall;                             /* 0xF8 */
    void *SetWatchdogTimer;                  /* 0x100 */
    void *ConnectController;                 /* 0x108 */
    void *DisconnectController;              /* 0x110 */
    void *OpenProtocol;                      /* 0x118 */
    void *CloseProtocol;                     /* 0x120 */
    void *OpenProtocolInformation;           /* 0x128 */
    void *ProtocolsPerHandle;                /* 0x130 */
    void *LocateHandleBuffer;                /* 0x138 */
    void *LocateProtocol;                    /* 0x140 */
    void *InstallMultipleProtocolInterfaces; /* 0x148 */
    void *UninstallMultipleProtocolInterfaces; /* 0x150 */
    void *CalculateCrc32;                    /* 0x158 */
    void *CopyMem;                           /* 0x160 */
    void *SetMem;                            /* 0x168 */
    void *CreateEventEx;                     /* 0x170 */
} EFI_BOOT_SERVICES;

/* Runtime Services: only SetVariable and ResetSystem are called. */
typedef enum {
    EfiResetCold = 0,
    EfiResetWarm = 1,
    EfiResetShutdown = 2,
    EfiResetPlatformSpecific = 3
} EFI_RESET_TYPE;

typedef EFI_STATUS (*EFI_SET_VARIABLE)(const CHAR16 *VariableName, const EFI_GUID *VendorGuid,
                                       uint32_t Attributes, uint64_t DataSize, void *Data);
typedef void (*EFI_RESET_SYSTEM)(EFI_RESET_TYPE ResetType, EFI_STATUS ResetStatus,
                                 uint64_t DataSize, void *ResetData);
typedef struct {
    EFI_TABLE_HEADER Hdr;
    void *GetTime;                           /* 0x18 */
    void *SetTime;                           /* 0x20 */
    void *GetWakeupTime;                     /* 0x28 */
    void *SetWakeupTime;                     /* 0x30 */
    void *SetVirtualAddressMap;              /* 0x38 */
    void *ConvertPointer;                    /* 0x40 */
    void *GetVariable;                       /* 0x48 */
    void *GetNextVariableName;               /* 0x50 */
    EFI_SET_VARIABLE SetVariable;            /* 0x58 */
    void *GetNextHighMonotonicCount;         /* 0x60 */
    EFI_RESET_SYSTEM ResetSystem;            /* 0x68 */
    void *UpdateCapsule;                     /* 0x70 */
    void *QueryCapsuleCapabilities;          /* 0x78 */
    void *QueryVariableInfo;                 /* 0x80 */
} EFI_RUNTIME_SERVICES;

typedef struct {
    EFI_TABLE_HEADER Hdr;                                   /* 0x00 */
    CHAR16 *FirmwareVendor;                                 /* 0x18 */
    uint32_t FirmwareRevision;                              /* 0x20 */
    EFI_HANDLE ConsoleInHandle;                             /* 0x28 */
    void *ConIn;                                            /* 0x30 */
    EFI_HANDLE ConsoleOutHandle;                            /* 0x38 */
    EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *ConOut;                /* 0x40 */
    EFI_HANDLE StandardErrorHandle;                         /* 0x48 */
    EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *StdErr;                /* 0x50 */
    EFI_RUNTIME_SERVICES *RuntimeServices;                  /* 0x58 */
    EFI_BOOT_SERVICES *BootServices;                        /* 0x60 */
    uint64_t NumberOfTableEntries;                          /* 0x68 */
    void *ConfigurationTable;                               /* 0x70 */
} EFI_SYSTEM_TABLE;

typedef struct {
    uint32_t Revision;          /* 0x00 */
    /* 4 bytes padding */
    EFI_HANDLE ParentHandle;    /* 0x08 */
    EFI_SYSTEM_TABLE *SystemTable; /* 0x10 */
    EFI_HANDLE DeviceHandle;    /* 0x18 */
    void *FilePath;             /* 0x20 */
    void *Reserved;             /* 0x28 */
    uint32_t LoadOptionsSize;   /* 0x30 */
    /* 4 bytes padding */
    void *LoadOptions;          /* 0x38 */
    void *ImageBase;            /* 0x40 */
    uint64_t ImageSize;         /* 0x48 */
    uint32_t ImageCodeType;     /* 0x50 */
    uint32_t ImageDataType;     /* 0x54 */
    void *Unload;               /* 0x58 */
} EFI_LOADED_IMAGE_PROTOCOL;

/* ------------------------------------------- layout checks (UEFI 2.10) */

_Static_assert(sizeof(void *) == 8, "64-bit UEFI only");
_Static_assert(sizeof(EFI_TABLE_HEADER) == 24, "EFI_TABLE_HEADER size");
_Static_assert(offsetof(EFI_TABLE_HEADER, Signature) == 0x00, "hdr");
_Static_assert(offsetof(EFI_TABLE_HEADER, Revision) == 0x08, "hdr");
_Static_assert(offsetof(EFI_TABLE_HEADER, HeaderSize) == 0x0c, "hdr");
_Static_assert(offsetof(EFI_TABLE_HEADER, CRC32) == 0x10, "hdr");
_Static_assert(offsetof(EFI_TABLE_HEADER, Reserved) == 0x14, "hdr");

_Static_assert(offsetof(EFI_SYSTEM_TABLE, FirmwareVendor) == 0x18, "ST");
_Static_assert(offsetof(EFI_SYSTEM_TABLE, ConOut) == 0x40, "ST ConOut");
_Static_assert(offsetof(EFI_SYSTEM_TABLE, StdErr) == 0x50, "ST StdErr");
_Static_assert(offsetof(EFI_SYSTEM_TABLE, RuntimeServices) == 0x58, "ST RT");
_Static_assert(offsetof(EFI_SYSTEM_TABLE, BootServices) == 0x60, "ST BS");
_Static_assert(offsetof(EFI_SYSTEM_TABLE, ConfigurationTable) == 0x70, "ST");
_Static_assert(sizeof(EFI_SYSTEM_TABLE) == 120, "ST size");

_Static_assert(offsetof(EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL, OutputString) == 0x08, "ConOut OutputString");

_Static_assert(offsetof(EFI_BOOT_SERVICES, HandleProtocol) == 0x98, "BS HandleProtocol");
_Static_assert(offsetof(EFI_BOOT_SERVICES, OpenProtocol) == 0x118, "BS OpenProtocol");
_Static_assert(sizeof(EFI_BOOT_SERVICES) == 376, "BS size");

_Static_assert(offsetof(EFI_RUNTIME_SERVICES, GetVariable) == 0x48, "RT GetVariable");
_Static_assert(offsetof(EFI_RUNTIME_SERVICES, SetVariable) == 0x58, "RT SetVariable");
_Static_assert(offsetof(EFI_RUNTIME_SERVICES, ResetSystem) == 0x68, "RT ResetSystem");
_Static_assert(sizeof(EFI_RUNTIME_SERVICES) == 136, "RT size");

_Static_assert(offsetof(EFI_LOADED_IMAGE_PROTOCOL, Reserved) == 0x28, "LI Reserved");
_Static_assert(offsetof(EFI_LOADED_IMAGE_PROTOCOL, LoadOptionsSize) == 0x30, "LI LoadOptionsSize");
_Static_assert(offsetof(EFI_LOADED_IMAGE_PROTOCOL, LoadOptions) == 0x38, "LI LoadOptions");
_Static_assert(sizeof(EFI_LOADED_IMAGE_PROTOCOL) == 96, "LI size");

_Static_assert(sizeof(EFI_GUID) == 16, "GUID size");

/* ------------------------------------------------------------- GUIDs */

/* EFI_LOADED_IMAGE_PROTOCOL_GUID 5B1B31A1-9562-11d2-8E3F-00A0C969723B */
static const EFI_GUID LoadedImageProtocolGuid = {
    0x5b1b31a1, 0x9562, 0x11d2, { 0x8e, 0x3f, 0x00, 0xa0, 0xc9, 0x69, 0x72, 0x3b }
};

/* EFI_GLOBAL_VARIABLE 8BE4DF61-93CA-11d2-AA0D-00E098032B8C */
static const EFI_GUID EfiGlobalVariableGuid = {
    0x8be4df61, 0x93ca, 0x11d2, { 0xaa, 0x0d, 0x00, 0xe0, 0x98, 0x03, 0x2b, 0x8c }
};

#define EFI_VARIABLE_NON_VOLATILE       0x00000001
#define EFI_VARIABLE_BOOTSERVICE_ACCESS 0x00000002
#define EFI_VARIABLE_RUNTIME_ACCESS     0x00000004

static const CHAR16 VarBootNext[] = { 'B', 'o', 'o', 't', 'N', 'e', 'x', 't', 0 };

/* ------------------------------------------------------------ helpers */

static EFI_SYSTEM_TABLE *gST;

static void print(const CHAR16 *s)
{
    if (gST && gST->ConOut && gST->ConOut->OutputString)
        gST->ConOut->OutputString(gST->ConOut, s);
}

static void print_hex(uint64_t v, unsigned digits)
{
    static const char hexd[] = "0123456789ABCDEF";
    CHAR16 buf[17];
    unsigned i;
    for (i = 0; i < digits; i++)
        buf[digits - 1 - i] = (CHAR16)hexd[(v >> (4 * i)) & 0xf];
    buf[digits] = 0;
    print(buf);
}

static int is_sep(CHAR16 c)
{
    return c == 0 || c == ' ' || c == '\t' || c == '\r' || c == '\n';
}

static int hexval(CHAR16 c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

/* Parse [0x|0X] + 1..4 hex digits. Returns 1 on success, 0 otherwise. */
static int parse_hex16(const CHAR16 *s, uint64_t len, uint16_t *out)
{
    uint64_t i = 0;
    unsigned ndig = 0;
    uint32_t v = 0;

    if (len >= 2 && s[0] == '0' && (s[1] == 'x' || s[1] == 'X'))
        i = 2;
    for (; i < len; i++) {
        int d = hexval(s[i]);
        if (d < 0)
            return 0;
        if (++ndig > 4)
            return 0;
        v = (v << 4) | (uint32_t)d;
    }
    if (ndig == 0)
        return 0;
    *out = (uint16_t)v;
    return 1;
}

/* ------------------------------------------------------------- entry */

EFI_STATUS efi_main(EFI_HANDLE ImageHandle, EFI_SYSTEM_TABLE *SystemTable)
{
    EFI_BOOT_SERVICES *BS;
    EFI_RUNTIME_SERVICES *RT;
    EFI_LOADED_IMAGE_PROTOCOL *LI = NULL;
    uint16_t boot_num = (uint16_t)(DEFAULT_BOOTNEXT);
    EFI_STATUS status;

    gST = SystemTable;
    if (!SystemTable || !SystemTable->BootServices || !SystemTable->RuntimeServices)
        return EFI_INVALID_PARAMETER;
    BS = SystemTable->BootServices;
    RT = SystemTable->RuntimeServices;

    status = BS->HandleProtocol(ImageHandle, (EFI_GUID *)&LoadedImageProtocolGuid, (void **)&LI);
    if (status == EFI_SUCCESS && LI && LI->LoadOptions && LI->LoadOptionsSize >= 2) {
        /* LoadOptions is UTF-16LE; it may or may not be NUL-terminated,
         * so bound everything by LoadOptionsSize. Read byte-wise via
         * uint8_t in case the buffer is only 2-byte aligned. */
        const uint8_t *raw = (const uint8_t *)LI->LoadOptions;
        uint64_t n = LI->LoadOptionsSize / 2;
        uint64_t i = 0;
        unsigned ntok = 0;
        uint64_t last_start = 0, last_len = 0;
        CHAR16 tok[8];

        /* cap at something sane (64 KiB) in case firmware lies */
        if (n > 32768)
            n = 32768;

        while (i < n) {
            CHAR16 c = (CHAR16)(raw[2 * i] | (raw[2 * i + 1] << 8));
            uint64_t start;
            if (is_sep(c)) {
                i++;
                continue;
            }
            start = i;
            while (i < n) {
                c = (CHAR16)(raw[2 * i] | (raw[2 * i + 1] << 8));
                if (is_sep(c))
                    break;
                i++;
            }
            ntok++;
            last_start = start;
            last_len = i - start;
        }

        if (ntok > 0) {
            uint16_t v;
            int ok = 0;
            if (last_len <= 6) {
                uint64_t k;
                for (k = 0; k < last_len; k++)
                    tok[k] = (CHAR16)(raw[2 * (last_start + k)] | (raw[2 * (last_start + k) + 1] << 8));
                ok = parse_hex16(tok, last_len, &v);
            }
            if (ok) {
                boot_num = v;
            } else if (ntok >= 2) {
                /* explicit argument given but not a valid boot number */
                static const CHAR16 msg[] = {
                    'b','o','o','t','n','e','x','t',':',' ','i','n','v','a','l','i','d',' ',
                    'b','o','o','t',' ','n','u','m','b','e','r',' ','\'','\0'
                };
                /* print prefix, the offending token (bounded), suffix */
                CHAR16 tb[7];
                uint64_t k, m = last_len > 6 ? 6 : last_len;
                static const CHAR16 tail[] = {
                    '\'',' ','(','e','x','p','e','c','t','e','d',' ','1','-','4',' ',
                    'h','e','x',' ','d','i','g','i','t','s',',',' ','e','.','g','.',' ',
                    '0','0','0','2',')','\r','\n', 0
                };
                print(msg);
                for (k = 0; k < m; k++)
                    tb[k] = (CHAR16)(raw[2 * (last_start + k)] | (raw[2 * (last_start + k) + 1] << 8));
                tb[m] = 0;
                print(tb);
                print(tail);
                return EFI_INVALID_PARAMETER;
            }
            /* ntok == 1 and not hex: just the image name/path -> default */
        }
    }

    status = RT->SetVariable(VarBootNext, &EfiGlobalVariableGuid,
                             EFI_VARIABLE_NON_VOLATILE | EFI_VARIABLE_BOOTSERVICE_ACCESS |
                             EFI_VARIABLE_RUNTIME_ACCESS,
                             sizeof(uint16_t), &boot_num);
    if (status != EFI_SUCCESS) {
        static const CHAR16 msg[] = {
            'b','o','o','t','n','e','x','t',':',' ','S','e','t','V','a','r','i','a','b','l','e',' ',
            'f','a','i','l','e','d',' ','(','s','t','a','t','u','s','=','0','x', 0
        };
        static const CHAR16 end[] = { ')','\r','\n', 0 };
        print(msg);
        print_hex(status, 16);
        print(end);
        return status;
    }

    {
        static const CHAR16 msg[] = {
            'b','o','o','t','n','e','x','t',':',' ','B','o','o','t','N','e','x','t','=', 0
        };
        static const CHAR16 end[] = { ',',' ','r','e','s','e','t','t','i','n','g','.','.','.','\r','\n', 0 };
        print(msg);
        print_hex(boot_num, 4);
        print(end);
    }

    RT->ResetSystem(EfiResetWarm, EFI_SUCCESS, 0, NULL);
    RT->ResetSystem(EfiResetCold, EFI_SUCCESS, 0, NULL);
    return EFI_SUCCESS;
}
