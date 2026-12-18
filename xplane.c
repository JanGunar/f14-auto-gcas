#include "xplane.h"

#include <arpa/inet.h>
#include <signal.h>
#include <stdint.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>

#define XPLANE_PORT 49000
#define RATE_HZ 50
#define COUNT 5

static const char *const names[COUNT] = {
    "sim/flightmodel/position/y_agl",
    "sim/flightmodel/position/true_airspeed",
    "sim/flightmodel/position/vpath",
    "sim/flightmodel/position/phi",
    "sim/flightmodel/forces/g_nrml",
};

static int sock = -1;
static struct sockaddr_in xplane;

static int send_msg(const char *msg, size_t size)
{
    return sendto(sock, msg, size, 0, (struct sockaddr *)&xplane, sizeof xplane) >= 0;
}

static void set_value(const char *name, float value)
{
    char msg[509] = "DREF";
    memcpy(msg + 5, &value, 4);
    strcpy(msg + 9, name);
    send_msg(msg, sizeof msg);
}

void xp_take_control(void) { set_value("sim/operation/override/override_joystick", 1); }

void xp_stick(double roll, double pitch)
{
    set_value("sim/joystick/yoke_roll_ratio", (float)roll);
    set_value("sim/joystick/yoke_pitch_ratio", (float)pitch);
}

void xp_throttle(double amount)
{
    set_value("sim/cockpit2/engine/actuators/throttle_ratio_all", (float)amount);
}

void xp_release(void)
{
    xp_stick(0, 0);
    set_value("sim/operation/override/override_joystick", 0);
}

static void on_stop(int sig)
{
    (void)sig;
    xp_release();
    _exit(1);
}

int xp_open(void)
{
    struct sockaddr_in local = {.sin_family = AF_INET};
    struct timeval timeout = {.tv_sec = 2};

    local.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    xplane = local;
    xplane.sin_port = htons(XPLANE_PORT);
    sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock < 0 || bind(sock, (struct sockaddr *)&local, sizeof local) < 0 ||
        setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof timeout) < 0)
        return 0;
    signal(SIGINT, on_stop);
    signal(SIGTERM, on_stop);

    for (int32_t i = 0; i < COUNT; i++) {
        char msg[413] = "RREF";
        int32_t rate = RATE_HZ;
        memcpy(msg + 5, &rate, 4);
        memcpy(msg + 9, &i, 4);
        strcpy(msg + 13, names[i]);
        if (!send_msg(msg, sizeof msg))
            return 0;
    }
    return 1;
}

int xp_read(Jet *jet)
{
    static float value[COUNT];
    static unsigned seen;
    char msg[1500];
    int flags = 0;

    for (;;) {
        ssize_t size = recv(sock, msg, sizeof msg, flags);
        if (size < 0 && flags)
            break;
        if (size < 0)
            return 0;
        if (size < 5 || memcmp(msg, "RREF", 4) != 0)
            continue;
        for (ssize_t at = 5; at + 8 <= size; at += 8) {
            int32_t i;
            memcpy(&i, msg + at, 4);
            if (i >= 0 && i < COUNT) {
                memcpy(&value[i], msg + at + 4, 4);
                seen |= 1u << i;
            }
        }
        if (seen == (1u << COUNT) - 1)
            flags = MSG_DONTWAIT;
    }
    *jet = (Jet){value[0], value[1], -value[2], value[3], value[4]};
    return 1;
}
