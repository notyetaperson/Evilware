#include "badusb_presets.h"

// Windows-oriented DuckyScript presets. Leading DELAY gives the host time to enumerate USB HID.
const BadUsbPreset BADUSB_PRESETS[BADUSB_PRESET_COUNT] = {
    {
        "Hello Notepad",
        "DELAY 2000\n"
        "GUI r\n"
        "DELAY 400\n"
        "STRING notepad\n"
        "ENTER\n"
        "DELAY 600\n"
        "STRING Hello from Evilware BadUSB!\n",
    },
    {
        "Open CMD",
        "DELAY 2000\n"
        "GUI r\n"
        "DELAY 400\n"
        "STRING cmd\n"
        "ENTER\n",
    },
    {
        "Calculator",
        "DELAY 2000\n"
        "GUI r\n"
        "DELAY 400\n"
        "STRING calc\n"
        "ENTER\n",
    },
    {
        "Lock Screen",
        "DELAY 1500\n"
        "GUI l\n",
    },
    {
        "Show Desktop",
        "DELAY 1500\n"
        "GUI d\n",
    },
    {
        "Task Manager",
        "DELAY 1500\n"
        "CTRL-SHIFT ESCAPE\n",
    },
    {
        "IP Config",
        "DELAY 2000\n"
        "GUI r\n"
        "DELAY 400\n"
        "STRING cmd\n"
        "ENTER\n"
        "DELAY 800\n"
        "STRING ipconfig\n"
        "ENTER\n",
    },
    {
        "Open Browser",
        "DELAY 2000\n"
        "GUI r\n"
        "DELAY 400\n"
        "STRING https://duckduckgo.com\n"
        "ENTER\n",
    },
    {
        "Type Email",
        "DELAY 2000\n"
        "STRING user@example.com\n"
        "TAB\n"
        "STRING Password123\n"
        "ENTER\n",
    },
    {
        "Evilware Banner",
        "DELAY 2000\n"
        "GUI r\n"
        "DELAY 400\n"
        "STRING notepad\n"
        "ENTER\n"
        "DELAY 600\n"
        "STRING === EVILWARE ===\n"
        "STRING Predatory firmware on T-Embed.\n"
        "STRING Unplug USB when done.\n",
    },
    {
        "PowerShell",
        "DELAY 2000\n"
        "GUI r\n"
        "DELAY 400\n"
        "STRING powershell\n"
        "ENTER\n",
    },
    {
        "Whoami",
        "DELAY 2000\n"
        "GUI r\n"
        "DELAY 400\n"
        "STRING cmd\n"
        "ENTER\n"
        "DELAY 700\n"
        "STRING whoami\n"
        "ENTER\n",
    },
    {
        "System Info",
        "DELAY 2000\n"
        "GUI r\n"
        "DELAY 400\n"
        "STRING cmd\n"
        "ENTER\n"
        "DELAY 700\n"
        "STRING systeminfo\n"
        "ENTER\n",
    },
    {
        "ARP Table",
        "DELAY 2000\n"
        "GUI r\n"
        "DELAY 400\n"
        "STRING cmd\n"
        "ENTER\n"
        "DELAY 700\n"
        "STRING arp -a\n"
        "ENTER\n",
    },
    {
        "Ping Google DNS",
        "DELAY 2000\n"
        "GUI r\n"
        "DELAY 400\n"
        "STRING cmd\n"
        "ENTER\n"
        "DELAY 700\n"
        "STRING ping 8.8.8.8 -n 4\n"
        "ENTER\n",
    },
    {
        "WiFi Profiles",
        "DELAY 2000\n"
        "GUI r\n"
        "DELAY 400\n"
        "STRING cmd\n"
        "ENTER\n"
        "DELAY 700\n"
        "STRING netsh wlan show profiles\n"
        "ENTER\n",
    },
    {
        "File Explorer",
        "DELAY 1500\n"
        "GUI e\n",
    },
    {
        "Downloads Folder",
        "DELAY 2000\n"
        "GUI r\n"
        "DELAY 400\n"
        "STRING shell:Downloads\n"
        "ENTER\n",
    },
    {
        "Registry Editor",
        "DELAY 2000\n"
        "GUI r\n"
        "DELAY 400\n"
        "STRING regedit\n"
        "ENTER\n",
    },
    {
        "Network Panel",
        "DELAY 2000\n"
        "GUI r\n"
        "DELAY 400\n"
        "STRING ncpa.cpl\n"
        "ENTER\n",
    },
    {
        "Paint",
        "DELAY 2000\n"
        "GUI r\n"
        "DELAY 400\n"
        "STRING mspaint\n"
        "ENTER\n",
    },
    {
        "Windows Settings",
        "DELAY 2000\n"
        "GUI r\n"
        "DELAY 400\n"
        "STRING ms-settings:\n"
        "ENTER\n",
    },
    {
        "Snip & Sketch",
        "DELAY 1500\n"
        "GUI SHIFT s\n",
    },
    {
        "Disk Cleanup",
        "DELAY 2000\n"
        "GUI r\n"
        "DELAY 400\n"
        "STRING cleanmgr\n"
        "ENTER\n",
    },
    {
        "Matrix CMD",
        "DELAY 2000\n"
        "GUI r\n"
        "DELAY 400\n"
        "STRING cmd\n"
        "ENTER\n"
        "DELAY 700\n"
        "STRING color 0a\n"
        "ENTER\n"
        "STRING echo Wake up, Neo...\n"
        "ENTER\n",
    },
};
