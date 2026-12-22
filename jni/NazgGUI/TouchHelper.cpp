#include <stdlib.h>
#include <sys/uio.h>
#include <sys/types.h>
#include <sys/syscall.h>
#include <sys/mman.h>
#include <dirent.h>
#include <fcntl.h>
#include <unistd.h>
#include <pthread.h>
#include <math.h> 
#include <stdint.h>
#include <stdbool.h>
#include <linux/input.h>
#include <linux/uinput.h>
#include <poll.h>
#include <time.h>
#include "imgui.h"
#include <errno.h>
#include <string>
#include <sys/stat.h>
#include "TouchHelper.h"

static pthread_mutex_t g_touchMutex = PTHREAD_MUTEX_INITIALIZER;

inline bool isInitialized = false;
int slot = 9;
int origfd, fd;
int Orientation;
int TouchReso[2];
bool readOnly;
pthread_t TouchLoop;
TouchFinger Finger[10];
input_event event[128];
int TouchSize[2], ScreeSize[2];
static char s_inputDevicePath[256] = "";

Vector2 Point;

struct input_absinfo absX, absY;

void setScreen(int x, int y) {
    ScreeSize[0] = x;
	ScreeSize[1] = y;
}

const char* getTouchDevicePath() {
    return s_inputDevicePath;
}

void setTouchOrientation(int o) {
    Orientation = o;
}

MTouch myTouch;
MTouch getTouch() {
    return myTouch;
}

static constexpr int kUIEventRing = 128;
static UITouchEvent s_uiEvents[kUIEventRing];
static uint32_t s_uiSeq = 0;
static bool s_pendingDown[10] = {};
static bool s_pendingUp[10] = {};

static void PushUIEventLocked(EventType type, int tid, int x, int y) {
    UITouchEvent& e = s_uiEvents[(size_t)(s_uiSeq % (uint32_t)kUIEventRing)];
    e.type = type;
    e.tid = tid;
    e.x = x;
    e.y = y;
    s_uiSeq++;
}

uint32_t Touch_CurrentSeq() {
    pthread_mutex_lock(&g_touchMutex);
    uint32_t seq = s_uiSeq;
    pthread_mutex_unlock(&g_touchMutex);
    return seq;
}

int Touch_ReadEvents(uint32_t* seq, UITouchEvent* out, int maxOut) {
    if (!seq || !out || maxOut <= 0) return 0;
    pthread_mutex_lock(&g_touchMutex);
    uint32_t total = s_uiSeq;
    uint32_t start = *seq;
    if (start > total) start = total;
    uint32_t fresh = total - start;
    if (fresh > (uint32_t)kUIEventRing) {
        *seq = total;
        pthread_mutex_unlock(&g_touchMutex);
        return 0;
    }
    uint32_t first = total - fresh;
    int n = 0;
    for (uint32_t i = 0; i < fresh && n < maxOut; i++) {
        out[n++] = s_uiEvents[(size_t)((first + i) % (uint32_t)kUIEventRing)];
    }
    *seq = total;
    pthread_mutex_unlock(&g_touchMutex);
    return n;
}

static void UploadLocked()
{
    int32_t tmpCnt = 0;
	memset(event, 0, sizeof(struct input_event) * 128);
    static bool s_btnDown = false;
    static bool s_btnDouble = false;
    int downs = 0;
    for (int i = 0; i < 10; i++) if (Finger[i].isDown) downs++;
    for (int i = 0; i < 10; i++)
    {
        if (!Finger[i].isDown) continue;
        if (tmpCnt + 10 >= 128) break;
        // Single-touch emulation follows slot 0 only: last-finger-wins
        // hijacks the joystick while multitouching.
        if (i == 0) {
            event[tmpCnt].type = EV_ABS;
            event[tmpCnt].code = ABS_X;
            event[tmpCnt].value = Finger[i].x;
            tmpCnt++;
            event[tmpCnt].type = EV_ABS;
            event[tmpCnt].code = ABS_Y;
            event[tmpCnt].value = Finger[i].y;
            tmpCnt++;
        }
        event[tmpCnt].type = EV_ABS;
        event[tmpCnt].code = ABS_MT_POSITION_X;
        event[tmpCnt].value = Finger[i].x;
        tmpCnt++;
        event[tmpCnt].type = EV_ABS;
        event[tmpCnt].code = ABS_MT_POSITION_Y;
        event[tmpCnt].value = Finger[i].y;
        tmpCnt++;
        event[tmpCnt].type = EV_ABS;
        event[tmpCnt].code = ABS_MT_TRACKING_ID;
        event[tmpCnt].value = Finger[i].tid;
        tmpCnt++;
        event[tmpCnt].type = EV_SYN;
        event[tmpCnt].code = SYN_MT_REPORT;
        event[tmpCnt].value = 0;
        tmpCnt++;
    }
    bool any = (tmpCnt > 0);
	if (!any)
	{
		event[tmpCnt].type = EV_SYN;
		event[tmpCnt].code = SYN_MT_REPORT;
		event[tmpCnt].value = 0;
		tmpCnt++;
	}
    bool dbl = (downs >= 2);
    if (dbl != s_btnDouble) {
        s_btnDouble = dbl;
        event[tmpCnt].type = EV_KEY;
        event[tmpCnt].code = BTN_TOOL_DOUBLETAP;
        event[tmpCnt].value = dbl ? 1 : 0;
        tmpCnt++;
    }
    if (any && !s_btnDown) {
        s_btnDown = true;
        event[tmpCnt].type = EV_KEY;
        event[tmpCnt].code = BTN_TOUCH;
        event[tmpCnt].value = 1;
        tmpCnt++;
        event[tmpCnt].type = EV_KEY;
        event[tmpCnt].code = BTN_TOOL_FINGER;
        event[tmpCnt].value = 1;
        tmpCnt++;
    } else if (!any && s_btnDown) {
        s_btnDown = false;
        event[tmpCnt].type = EV_KEY;
        event[tmpCnt].code = BTN_TOUCH;
        event[tmpCnt].value = 0;
        tmpCnt++;
        event[tmpCnt].type = EV_KEY;
        event[tmpCnt].code = BTN_TOOL_FINGER;
        event[tmpCnt].value = 0;
        tmpCnt++;
    }
	event[tmpCnt].type = EV_SYN;
	event[tmpCnt].code = SYN_REPORT;
	event[tmpCnt].value = 0;
	tmpCnt++;
    if(!readOnly)
	    write(fd, event, sizeof(struct input_event) * tmpCnt);
}

void Upload()
{
    pthread_mutex_lock(&g_touchMutex);
    UploadLocked();
    pthread_mutex_unlock(&g_touchMutex);
}

Vector2 RotatePoint(Vector2 Rotate) {
    if (Orientation == 0) {
        return Vector2(Rotate.x / TouchReso[0], Rotate.y / TouchReso[1]);
    }
    Vector2 Point(Rotate.x, Rotate.y);
    if (Orientation == 3) {
        Point.x = (float)TouchSize[1] - Rotate.y;
        Point.y = Rotate.x;
    } else if (Orientation == 2) {
        Point.x = (float)TouchSize[0] - Rotate.x;
        Point.y = (float)TouchSize[1] - Rotate.y;
    } else if (Orientation == 1) {
        Point.x = Rotate.y;
        Point.y = (float)TouchSize[0] - Rotate.x;
    }
    return {Point.x / TouchReso[0], Point.y / TouchReso[1] };

}

void *TypeA(void*)
{
    int latest = 0;
    int latestID = 0;
	float x_now = 0, y_now = 0;
	struct input_event ie;
	struct input_event key;
	struct pollfd pfd = { origfd, POLLIN, 0 };
	while (isInitialized)
	{
        int ret = poll(&pfd, 1, 100);
        if (ret < 0) {
            if (errno == EINTR) continue;
            break;
        }
        if (ret == 0) continue;
        if (!(pfd.revents & POLLIN)) continue;

        int n = read(origfd, &ie, sizeof(struct input_event));
        if (n < (int)sizeof(struct input_event)) {
            if (n < 0 && errno == EINTR) continue;
            break;
        }

        if (ie.code == ABS_MT_SLOT) {
            latest = ie.value;
        }
        if (ie.code == ABS_MT_TRACKING_ID) {
            pthread_mutex_lock(&g_touchMutex);
            if (ie.value == -1) {
                Finger[latest].isDown = false;
                if (latest >= 0 && latest < 10) s_pendingUp[latest] = true;
                myTouch.type = EventType::TouchUp;
				ImGui::GetIO().MouseDown[0] = Finger[latest].isDown;
            } else {
                Finger[latest].isDown = true;
                Finger[latest].tid = ie.value;
                if (latest >= 0 && latest < 10) s_pendingDown[latest] = true;
				ImGui::GetIO().MouseDown[0] = Finger[latest].isDown;
                myTouch.type = EventType::TouchDown;
                latestID = ie.value;
                if(ie.value != myTouch.lastTrackID) {
                    myTouch.lastTrackID = ie.value;
                    myTouch.initialX = -1;
                    myTouch.initialY = -1;
                }
            }
            pthread_mutex_unlock(&g_touchMutex);
        }
        if (ie.code == ABS_MT_POSITION_X) {
            pthread_mutex_lock(&g_touchMutex);
            Finger[latest].x = ie.value;
			x_now = Finger[latest].x;
            myTouch.x = ie.value;
            if(myTouch.initialX == -1 && latestID == myTouch.lastTrackID)
                myTouch.initialX = ie.value;
            pthread_mutex_unlock(&g_touchMutex);
        }
        if (ie.code == ABS_MT_POSITION_Y) {
            pthread_mutex_lock(&g_touchMutex);
            Finger[latest].y = ie.value;
			y_now = Finger[latest].y;
            myTouch.y = ie.value;
            if(myTouch.initialY == -1 && latestID == myTouch.lastTrackID)
                myTouch.initialY = ie.value;
            pthread_mutex_unlock(&g_touchMutex);
        }
        if (ie.code == SYN_REPORT) {
            pthread_mutex_lock(&g_touchMutex);
            for (int s = 0; s < 10; s++) {
                if (s_pendingUp[s]) {
                    PushUIEventLocked(EventType::TouchUp, Finger[s].tid, Finger[s].x, Finger[s].y);
                    s_pendingUp[s] = false;
                }
            }
            for (int s = 0; s < 10; s++) {
                if (s_pendingDown[s]) {
                    PushUIEventLocked(EventType::TouchDown, Finger[s].tid, Finger[s].x, Finger[s].y);
                    s_pendingDown[s] = false;
                }
            }
            UploadLocked();
            pthread_mutex_unlock(&g_touchMutex);
        }
        if (ie.code == KEY_APPSELECT || ie.code == KEY_BACK) {
            key.type = ie.type;
            key.code = ie.code;
            key.value = ie.value;
            if(!readOnly)
                write(fd, &key, sizeof(key));
        }
		Point = RotatePoint(Vector2(x_now, y_now));  
        ImGui::GetIO().MousePos = ImVec2(Point.x, Point.y);	
	}
	return 0;
}

char *RandStr(char *str, const int len)
{
    int i;
    srand(time(NULL));
    for (i = 0; i < len; ++i)
    {
        switch ((rand() % 3))
        {
            case 1:
                str[i] = 'A' + rand() % 26;
            break;
            case 2:
                str[i] = 'a' + rand() % 26;
            break;
            default:
                str[i] = '0' + rand() % 10;
            break;
        }
    }
    str[i] = '\0';
    return str;
}

static bool checkDeviceIsTouch(int fd) {
    uint8_t *abs_bits = NULL;
    ssize_t abs_bits_size = 0;
    int abs_res;
    bool has_slot = false, has_x = false, has_y = false;
    struct input_absinfo abs{};
    while (true) {
        abs_res = ioctl(fd, EVIOCGBIT(EV_ABS, abs_bits_size), abs_bits);
        if (abs_res < abs_bits_size)
            break;
        ssize_t new_size = abs_res + 16;
        if (new_size > 65536 || new_size <= 0)
            break;
        abs_bits = (uint8_t *) realloc(abs_bits, new_size);
        abs_bits_size = new_size;
    }
    for (int j = 0; j < abs_res; j++) {
        for (int k = 0; k < 8; k++) {
            if (abs_bits[j] & 1 << k && ioctl(fd, EVIOCGABS(j * 8 + k), &abs) == 0) {
                int code = j * 8 + k;
                if (code == ABS_MT_SLOT) has_slot = true;
                else if (code == ABS_MT_POSITION_X) has_x = true;
                else if (code == ABS_MT_POSITION_Y) has_y = true;
            }
        }
    }
    free(abs_bits);
    if (!has_slot || !has_x || !has_y) return false;

    // Real touchscreens must have BTN_TOUCH in EV_KEY; gesture/virtual devices often lack it
    uint8_t key_bits[KEY_MAX / 8 + 1] = {};
    if (ioctl(fd, EVIOCGBIT(EV_KEY, sizeof(key_bits)), key_bits) < 0)
        return false;
    if (!((key_bits[BTN_TOUCH / 8] >> (BTN_TOUCH % 8)) & 1))
        return false;

    return true;
}

bool Touch_Init(int screen_x, int screen_y, bool read_only) {
    char origI[256];
    readOnly = read_only;

    struct stat st;
    if (stat("/dev/input", &st) != 0 || !S_ISDIR(st.st_mode)) {
        printf("[-] /dev/input does not exist or is not a directory.\n");
        return false;
    }

    bool found = false;
    DIR* dir = opendir("/dev/input");
    if (!dir) {
        perror("[-] Failed to open /dev/input");
        return false;
    }

    struct dirent* entry;
    while ((entry = readdir(dir)) != nullptr) {
        std::string filename = entry->d_name;
        if (filename.find("event") == std::string::npos)
            continue;

        std::string devicePath = "/dev/input/" + filename;
        int fd = open(devicePath.c_str(), O_RDWR);
        if (fd < 0) continue;

        if (checkDeviceIsTouch(fd)) {
            if (ioctl(fd, EVIOCGABS(ABS_MT_POSITION_X), &absX) == 0 &&
                ioctl(fd, EVIOCGABS(ABS_MT_POSITION_Y), &absY) == 0) {
                origfd = fd;
                strncpy(s_inputDevicePath, devicePath.c_str(), sizeof(s_inputDevicePath) - 1);
                s_inputDevicePath[sizeof(s_inputDevicePath) - 1] = '\0';
                printf("[+] Touch device: %s\n", devicePath.c_str());
                found = true;

                if (!readOnly) {
                    if (ioctl(fd, EVIOCGRAB, 1)) {
                        printf("[-] EVIOCGRAB failed (%s), falling back to read-only touch\n", strerror(errno));
                        readOnly = true;
                    }
                }
            } else {
                close(fd);
            }
        } else {
            close(fd);
        }
    }
    closedir(dir);

    if (!found) {
        printf("[-] No touch device found\n");
        return false;
    }

    TouchSize[0] = absX.maximum + 1;
    TouchSize[1] = absY.maximum + 1;
	
    ScreeSize[0] = screen_x;
	ScreeSize[1] = screen_y;
    if (ScreeSize[0] > ScreeSize[1]) {
        int tmp = ScreeSize[1];
        ScreeSize[1] = ScreeSize[0];
        ScreeSize[0] = tmp;
	}
    TouchReso[0] = TouchSize[0] / ScreeSize[0];
    TouchReso[1] = TouchSize[1] / ScreeSize[1];
    if (TouchReso[0] == 0 || TouchReso[1] == 0) {
        TouchReso[0] = 1;
        TouchReso[1] = 1;
    }
	
    
    if(!read_only) {

        struct uinput_user_dev ui_dev;
        int uinp_fd = open("/dev/uinput", O_WRONLY | O_NONBLOCK);
        if (uinp_fd == -1) {
        	printf("Unable to open uinput, please check if you have root privileges\n, %s\n", strerror(errno));
        	return false;
        }

        ioctl(uinp_fd, UI_SET_PROPBIT, INPUT_PROP_DIRECT);
        ioctl(uinp_fd, UI_SET_EVBIT, EV_ABS);
        ioctl(uinp_fd, UI_SET_ABSBIT, ABS_X);
        ioctl(uinp_fd, UI_SET_ABSBIT, ABS_Y);
        ioctl(uinp_fd, UI_SET_ABSBIT, ABS_MT_POSITION_X);
        ioctl(uinp_fd, UI_SET_ABSBIT, ABS_MT_POSITION_Y);
        ioctl(uinp_fd, UI_SET_ABSBIT, ABS_MT_TRACKING_ID);
        ioctl(uinp_fd, UI_SET_EVBIT, EV_SYN);
        ioctl(uinp_fd, UI_SET_EVBIT, EV_KEY);
        ioctl(uinp_fd, UI_SET_KEYBIT, BTN_TOUCH);
        ioctl(uinp_fd, UI_SET_KEYBIT, BTN_TOOL_FINGER);
        ioctl(uinp_fd, UI_SET_KEYBIT, BTN_TOOL_DOUBLETAP);
        ioctl(uinp_fd, UI_SET_KEYBIT, KEY_BACK);
        ioctl(uinp_fd, UI_SET_KEYBIT, KEY_APPSELECT);
        
        char TouchName[15];
        memset(&ui_dev, 0, sizeof(ui_dev));
        strncpy(ui_dev.name, RandStr(TouchName, 10), UINPUT_MAX_NAME_SIZE);
        ui_dev.id.bustype = BUS_USB;
        ui_dev.id.vendor = rand() % 15;
        ui_dev.id.product = rand() % 15;
        ui_dev.id.version = rand() % 15;
        
        ui_dev.absmin[ABS_X] = 0;
        ui_dev.absmax[ABS_X] = absX.maximum;
        ui_dev.absmin[ABS_Y] = 0;
        ui_dev.absmax[ABS_Y] = absY.maximum;
        ui_dev.absmin[ABS_MT_POSITION_X] = 0;
        ui_dev.absmax[ABS_MT_POSITION_X] = absX.maximum;
        ui_dev.absmin[ABS_MT_POSITION_Y] = 0;
        ui_dev.absmax[ABS_MT_POSITION_Y] = absY.maximum;
        ui_dev.absmin[ABS_MT_TRACKING_ID] = 0;
        ui_dev.absmax[ABS_MT_TRACKING_ID] = 65535;
        
        write(uinp_fd, &ui_dev, sizeof(ui_dev));
        if (ioctl(uinp_fd, UI_DEV_CREATE)) {
        	printf("无法创建uinput设备\n");
        	return false;
        }
        
        fd = uinp_fd;

    }
    
	pthread_create(&TouchLoop, NULL, TypeA, NULL);
    return isInitialized = true;
}

void Touch_Close() {
    pthread_mutex_lock(&g_touchMutex);
    if(isInitialized) {
        if (!readOnly)
            ioctl(origfd, EVIOCGRAB, 0);
        close(origfd);
        origfd = 0;
    }

    if (fd > 0) {
        ioctl(fd, UI_DEV_DESTROY);
        close(fd);
        fd = 0;
    }
    isInitialized = false;
    pthread_mutex_unlock(&g_touchMutex);
}

void Touch_Up()
{
    pthread_mutex_lock(&g_touchMutex);
    Finger[slot].isDown = false;
    UploadLocked();
    pthread_mutex_unlock(&g_touchMutex);
}

static void TouchDownSlot(int s, float pixelX, float pixelY, int tid) {
    if (s < 0 || s > 9) return;
    Finger[s].x = (int)(pixelX * TouchReso[0]);
    Finger[s].y = (int)(pixelY * TouchReso[1]);
    Finger[s].isDown = true;
    Finger[s].tid = tid;
    UploadLocked();
}

static void TouchUpSlot(int s) {
    if (s < 0 || s > 9) return;
    Finger[s].isDown = false;
    UploadLocked();
}

void Touch_Down2(float pixelX, float pixelY) {
    pthread_mutex_lock(&g_touchMutex);
    TouchDownSlot(6, pixelX, pixelY, 119);
    pthread_mutex_unlock(&g_touchMutex);
}

void Touch_Move2(float x, float y) {
    Touch_Down2(x, y);
}

void Touch_Up2() {
    pthread_mutex_lock(&g_touchMutex);
    TouchUpSlot(6);
    pthread_mutex_unlock(&g_touchMutex);
}


void Touch_Down(int x, int y)
{
    pthread_mutex_lock(&g_touchMutex);
	Finger[slot].x = x * TouchReso[0];
	Finger[slot].y = y * TouchReso[1];
	Finger[slot].isDown = true;
	Finger[slot].tid = 117;
	UploadLocked();
    pthread_mutex_unlock(&g_touchMutex);
}

void Touch_Move(int s, int x, int y)
{
    pthread_mutex_lock(&g_touchMutex);
	Finger[slot].x = x * TouchReso[0];
	Finger[slot].y = y * TouchReso[1];
	Finger[slot].isDown = true;
	UploadLocked();
    pthread_mutex_unlock(&g_touchMutex);
}
