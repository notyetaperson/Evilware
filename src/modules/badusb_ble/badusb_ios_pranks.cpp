#include "badusb_ios_pranks.h"

// iOS/iPadOS pranks via USB HID keyboard. Focus a text field first, or use Spotlight (GUI+SPACE).
// GUI = Command on Apple devices.
const BadUsbPreset BADUSB_IOS_PRANKS[BADUSB_IOS_PRANK_COUNT] = {
    {
        "Urgent Warning",
        "DELAY 2000\n"
        "STRING URGENT: Your iPhone has detected 3 ghosts in the camera roll.\n",
    },
    {
        "iCloud Full",
        "DELAY 2000\n"
        "STRING ALERT: iCloud is 42069% full. Delete your selfies immediately.\n",
    },
    {
        "Siri Confession",
        "DELAY 2000\n"
        "STRING Siri told me everything. Nice search history, by the way.\n",
    },
    {
        "FBI Meme",
        "DELAY 2000\n"
        "STRING FBI OPEN UP (just kidding... unless?)\n",
    },
    {
        "Hacked Joke",
        "DELAY 2000\n"
        "STRING You have been hacked by Evilware. Psych! Plug in a real keyboard much?\n",
    },
    {
        "Rick Roll",
        "DELAY 2000\n"
        "STRING Never gonna give you up, never gonna let you down...\n",
    },
    {
        "Ex Text",
        "DELAY 2000\n"
        "STRING Hey... I miss you. JK wrong number. Or is it?\n",
    },
    {
        "Battery Virus",
        "DELAY 2000\n"
        "STRING WARNING: Battery virus detected. Download more RAM to fix.\n",
    },
    {
        "Mom Calling",
        "DELAY 2000\n"
        "STRING MOM IS CALLING PICK UP PICK UP PICK UP\n",
    },
    {
        "Love Confession",
        "DELAY 2000\n"
        "STRING I love you. There. Now send that to your crush yourself.\n",
    },
    {
        "Emoji Spam",
        "DELAY 2000\n"
        "STRING clown clown skull fire 100 sparkles poop ghost alien robot\n",
    },
    {
        "PANIC MODE",
        "DELAY 2000\n"
        "STRING PANIC PANIC PANIC EVERYTHING IS FINE PROBABLY\n",
    },
    {
        "Duck Facts",
        "DELAY 2000\n"
        "STRING A duck's quack echoes. Your secrets don't. Be careful.\n",
    },
    {
        "Shakespeare",
        "DELAY 2000\n"
        "STRING Thou art a USB keyboard, thy prank most foul.\n",
    },
    {
        "Fake Breakup",
        "DELAY 2000\n"
        "STRING We need to talk. About how gullible you are. April fools!\n",
    },
    {
        "CEO Email",
        "DELAY 2000\n"
        "STRING Dear employee, you are promoted to Chief Prank Officer. Regards, CEO\n",
    },
    {
        "Self Destruct",
        "DELAY 2000\n"
        "STRING This message will self destruct in 3... 2... 1... jk keyboards can't explode\n",
    },
    {
        "Lorem Ipsum",
        "DELAY 2000\n"
        "STRING Lorem ipsum dolor sit amet, your phone is now speaking Latin.\n",
    },
    {
        "Crypto Joke",
        "DELAY 2000\n"
        "STRING Your wallet seed phrase is: nice try scammer\n",
    },
    {
        "Slack Message",
        "DELAY 2000\n"
        "STRING @channel I am working very hard and definitely not getting pranked\n",
    },
    {
        "Autocorrect Hell",
        "DELAY 2000\n"
        "STRING Ducking autocorrect ducking ducking ducking thanks Apple\n",
    },
    {
        "Package Delivered",
        "DELAY 2000\n"
        "STRING Your package was delivered to the moon. Tracking: LOL404\n",
    },
    {
        "Apple ID Login",
        "DELAY 2000\n"
        "STRING Someone in Antarctica signed into your Apple ID. Stay frosty.\n",
    },
    {
        "Dad Joke",
        "DELAY 2000\n"
        "STRING Why did the iPhone go to therapy? Too many unresolved notifications.\n",
    },
    {
        "Pirate Mode",
        "DELAY 2000\n"
        "STRING Arr matey, yer phone be boarded by the Evilware crew. Yo ho ho!\n",
    },
    {
        "Yoda Text",
        "DELAY 2000\n"
        "STRING Pranked, you have been. Wise, reading this was not.\n",
    },
    {
        "Keyboard Smash",
        "DELAY 2000\n"
        "STRING asdfghjkl qwertyuiop zxcvbnm help the cat walked on me\n",
    },
    {
        "Lottery Win",
        "DELAY 2000\n"
        "STRING CONGRATS! You won 0 dollars and a free sense of suspicion.\n",
    },
    {
        "Read Receipt",
        "DELAY 2000\n"
        "STRING left you on read left you on read left you on read\n",
    },
    {
        "Evilware Tag",
        "DELAY 2000\n"
        "STRING Evilware was here. Unplug this keyboard and act normal.\n",
    },
    {
        "Spotlight: Aliens",
        "DELAY 2000\n"
        "GUI SPACE\n"
        "DELAY 600\n"
        "STRING signs of aliens in my room\n"
        "ENTER\n",
    },
    {
        "Spotlight: History",
        "DELAY 2000\n"
        "GUI SPACE\n"
        "DELAY 600\n"
        "STRING how to delete search history fast\n"
        "ENTER\n",
    },
    {
        "Spotlight: Parents",
        "DELAY 2000\n"
        "GUI SPACE\n"
        "DELAY 600\n"
        "STRING hide apps from parents\n"
        "ENTER\n",
    },
    {
        "Spotlight: Overheating",
        "DELAY 2000\n"
        "GUI SPACE\n"
        "DELAY 600\n"
        "STRING why is my iphone so hot\n"
        "ENTER\n",
    },
    {
        "Spotlight: Surveillance",
        "DELAY 2000\n"
        "GUI SPACE\n"
        "DELAY 600\n"
        "STRING is someone watching me through camera\n"
        "ENTER\n",
    },
    {
        "Spotlight: Ex",
        "DELAY 2000\n"
        "GUI SPACE\n"
        "DELAY 600\n"
        "STRING how to block my ex forever\n"
        "ENTER\n",
    },
    {
        "Spotlight: Rickroll",
        "DELAY 2000\n"
        "GUI SPACE\n"
        "DELAY 600\n"
        "STRING never gonna give you up youtube\n"
        "ENTER\n",
    },
    {
        "Spotlight: Calculator",
        "DELAY 2000\n"
        "GUI SPACE\n"
        "DELAY 600\n"
        "STRING calculator\n"
        "ENTER\n",
    },
    {
        "Spotlight: Notes",
        "DELAY 2000\n"
        "GUI SPACE\n"
        "DELAY 600\n"
        "STRING notes\n"
        "ENTER\n"
        "DELAY 1200\n"
        "STRING Top secret: user fell for USB keyboard prank.\n",
    },
    {
        "Spotlight: Maps",
        "DELAY 2000\n"
        "GUI SPACE\n"
        "DELAY 600\n"
        "STRING maps\n"
        "ENTER\n"
        "DELAY 1200\n"
        "STRING Bermuda Triangle\n",
    },
    {
        "Spotlight: Weather",
        "DELAY 2000\n"
        "GUI SPACE\n"
        "DELAY 600\n"
        "STRING weather tomorrow apocalypse\n"
        "ENTER\n",
    },
    {
        "Spotlight: Settings",
        "DELAY 2000\n"
        "GUI SPACE\n"
        "DELAY 600\n"
        "STRING settings\n"
        "ENTER\n",
    },
    {
        "Spotlight: Photos",
        "DELAY 2000\n"
        "GUI SPACE\n"
        "DELAY 600\n"
        "STRING photos\n"
        "ENTER\n",
    },
    {
        "Spotlight: Safari",
        "DELAY 2000\n"
        "GUI SPACE\n"
        "DELAY 600\n"
        "STRING safari\n"
        "ENTER\n",
    },
    {
        "Spotlight: Memes",
        "DELAY 2000\n"
        "GUI SPACE\n"
        "DELAY 600\n"
        "STRING funny cat memes 3am\n"
        "ENTER\n",
    },
    {
        "Spotlight: Wiki",
        "DELAY 2000\n"
        "GUI SPACE\n"
        "DELAY 600\n"
        "STRING how usb keyboards work\n"
        "ENTER\n",
    },
    {
        "Spotlight: Therapy",
        "DELAY 2000\n"
        "GUI SPACE\n"
        "DELAY 600\n"
        "STRING therapists near me for prank victims\n"
        "ENTER\n",
    },
    {
        "Spotlight: Screen Time",
        "DELAY 2000\n"
        "GUI SPACE\n"
        "DELAY 600\n"
        "STRING screen time embarrassingly high\n"
        "ENTER\n",
    },
    {
        "Spotlight: Password",
        "DELAY 2000\n"
        "GUI SPACE\n"
        "DELAY 600\n"
        "STRING forgot my password again\n"
        "ENTER\n",
    },
    {
        "Spotlight: Evilware",
        "DELAY 2000\n"
        "GUI SPACE\n"
        "DELAY 600\n"
        "STRING evilware badusb prank\n"
        "ENTER\n",
    },
};
