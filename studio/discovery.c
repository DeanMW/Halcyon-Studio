// Windows metadata only. No read/write access, input capture or HID reports.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <hidsdi.h>
#include <cfgmgr32.h>
#include <stdlib.h>
#include <shlwapi.h>

// Count matching collections. A failed scan must not look like a disconnected board.
int studio_scan_hid(void) {
    GUID hid;
    HidD_GetHidGuid(&hid);
    ULONG chars = 0;
    if (CM_Get_Device_Interface_List_SizeW(&chars, &hid, NULL,
            CM_GET_DEVICE_INTERFACE_LIST_PRESENT) != CR_SUCCESS || !chars) return -1;
    WCHAR *paths = calloc(chars, sizeof(WCHAR));
    if (!paths) return -1;
    int count = 0;
    if (CM_Get_Device_Interface_ListW(&hid, NULL, paths, chars,
            CM_GET_DEVICE_INTERFACE_LIST_PRESENT) != CR_SUCCESS) {
        free(paths);
        return -1;
    }
    for (WCHAR *p = paths; *p; p += wcslen(p) + 1) {
        if (!StrStrIW(p, L"vid_8d1d&pid_ea1d")) continue;
        HANDLE dev = CreateFileW(p, 0, FILE_SHARE_READ | FILE_SHARE_WRITE,
                                 NULL, OPEN_EXISTING, 0, NULL);
        if (dev == INVALID_HANDLE_VALUE) { count = -1; break; }
        HIDD_ATTRIBUTES attr = { .Size = sizeof(attr) };
        PHIDP_PREPARSED_DATA data = NULL;
        HIDP_CAPS caps;
        if (!HidD_GetAttributes(dev, &attr) || !HidD_GetPreparsedData(dev, &data) ||
            HidP_GetCaps(data, &caps) != HIDP_STATUS_SUCCESS) {
            count = -1;
        } else if (attr.VendorID == 0x8d1d && attr.ProductID == 0xea1d &&
                   caps.UsagePage == 0xff60 && caps.Usage == 0x61) {
            // Windows counts the report ID prefix even for unnumbered reports.
            if (caps.InputReportByteLength != 33 || caps.OutputReportByteLength != 33)
                count = -2;
            else
                ++count;
        }
        if (data) HidD_FreePreparsedData(data);
        CloseHandle(dev);
        if (count < 0) break;
    }
    free(paths);
    return count;
}
