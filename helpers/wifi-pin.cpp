#include <cstddef>
#include <cstdio>
#include <cstring>
#include <string>

#include <cerrno>
#include <csignal>

#include <dirent.h>
#include <poll.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <sys/un.h>
#include <unistd.h>

static const char *const controlDirectory = "/var/run/wpa_supplicant";
static const int heartbeatTimeoutMs = 10000;
static volatile sig_atomic_t stopRequested = 0;

static bool isControlSocket(const std::string &name)
{
    struct stat info;
    const std::string path = std::string(controlDirectory) + "/" + name;
    return stat(path.c_str(), &info) == 0 && S_ISSOCK(info.st_mode);
}

static std::string findInterface()
{
    if (isControlSocket("wlan0")) {
        return "wlan0";
    }

    DIR *directory = opendir(controlDirectory);
    if (!directory) {
        return std::string();
    }

    std::string found;
    while (dirent *entry = readdir(directory)) {
        const std::string name = entry->d_name;
        if (name[0] != '.' && name.compare(0, 3, "p2p") != 0 && isControlSocket(name)) {
            found = name;
            break;
        }
    }
    closedir(directory);
    return found;
}

static bool request(const std::string &interface, const std::string &command, std::string &reply)
{
    const int fd = socket(AF_UNIX, SOCK_DGRAM, 0);
    if (fd < 0) {
        return false;
    }

    sockaddr_un local = {};
    local.sun_family = AF_UNIX;
    snprintf(local.sun_path + 1, sizeof(local.sun_path) - 1, "moonlight-wifi-pin-%d", int(getpid()));
    const socklen_t localLength = socklen_t(offsetof(sockaddr_un, sun_path) + 1 + strlen(local.sun_path + 1));

    sockaddr_un remote = {};
    remote.sun_family = AF_UNIX;
    snprintf(remote.sun_path, sizeof(remote.sun_path), "%s/%s", controlDirectory, interface.c_str());

    timeval timeout = {2, 0};
    setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));

    bool ok = bind(fd, reinterpret_cast<sockaddr *>(&local), localLength) == 0
        && connect(fd, reinterpret_cast<sockaddr *>(&remote), sizeof(remote)) == 0
        && send(fd, command.data(), command.size(), 0) == ssize_t(command.size());

    if (ok) {
        char buffer[4096];
        const ssize_t length = recv(fd, buffer, sizeof(buffer), 0);
        ok = length > 0;
        if (ok) {
            reply.assign(buffer, size_t(length));
        }
    }

    close(fd);
    return ok;
}

static std::string statusValue(const std::string &status, const std::string &key)
{
    const std::string prefix = key + "=";
    size_t start = 0;
    while (start < status.size()) {
        size_t end = status.find('\n', start);
        if (end == std::string::npos) {
            end = status.size();
        }
        if (status.compare(start, prefix.size(), prefix) == 0) {
            return status.substr(start + prefix.size(), end - start - prefix.size());
        }
        start = end + 1;
    }
    return std::string();
}

static bool succeeded(const std::string &reply)
{
    return reply.compare(0, 2, "OK") == 0;
}

static int pin(const std::string &interface)
{
    std::string status;
    if (!request(interface, "STATUS", status)) {
        fprintf(stderr, "wifi-pin: no reply from wpa_supplicant on %s\n", interface.c_str());
        return 1;
    }

    const std::string frequency = statusValue(status, "freq");
    if (statusValue(status, "wpa_state") != "COMPLETED" || frequency.empty()) {
        fprintf(stderr, "wifi-pin: %s is not connected\n", interface.c_str());
        return 1;
    }

    std::string reply;
    if (!request(interface, "SET freq_list " + frequency, reply) || !succeeded(reply)) {
        fprintf(stderr, "wifi-pin: failed to pin %s to %s MHz\n", interface.c_str(), frequency.c_str());
        return 1;
    }

    printf("wifi-pin: %s pinned to %s MHz\n", interface.c_str(), frequency.c_str());
    return 0;
}

static int unpin(const std::string &interface)
{
    std::string reply;
    if (!request(interface, "SET freq_list ", reply) || !succeeded(reply)) {
        fprintf(stderr, "wifi-pin: failed to unpin %s\n", interface.c_str());
        return 1;
    }

    printf("wifi-pin: %s unpinned\n", interface.c_str());
    return 0;
}

static void requestStop(int)
{
    stopRequested = 1;
}

static void waitForOwner()
{
    struct sigaction action = {};
    action.sa_handler = requestStop;
    sigaction(SIGTERM, &action, nullptr);
    sigaction(SIGINT, &action, nullptr);
    sigaction(SIGHUP, &action, nullptr);
    signal(SIGPIPE, SIG_IGN);

    pollfd input = {STDIN_FILENO, POLLIN, 0};
    while (!stopRequested) {
        const int ready = poll(&input, 1, heartbeatTimeoutMs);
        if (ready < 0 && errno == EINTR) {
            continue;
        }
        if (ready <= 0) {
            fprintf(stderr, "wifi-pin: owner stopped sending heartbeats\n");
            return;
        }

        char buffer[64];
        if (read(STDIN_FILENO, buffer, sizeof(buffer)) <= 0) {
            return;
        }
    }
}

static int hold(const std::string &interface)
{
    if (pin(interface) != 0) {
        return 1;
    }

    waitForOwner();
    return unpin(interface);
}

int main(int argc, char *argv[])
{
    const bool known = argc == 2
        && (strcmp(argv[1], "pin") == 0 || strcmp(argv[1], "unpin") == 0 || strcmp(argv[1], "hold") == 0);
    if (!known) {
        fprintf(stderr, "usage: wifi-pin pin|unpin|hold\n");
        return 2;
    }

    const std::string interface = findInterface();
    if (interface.empty()) {
        fprintf(stderr, "wifi-pin: no wpa_supplicant control socket in %s\n", controlDirectory);
        return 1;
    }

    if (strcmp(argv[1], "hold") == 0) {
        return hold(interface);
    }
    return strcmp(argv[1], "pin") == 0 ? pin(interface) : unpin(interface);
}
