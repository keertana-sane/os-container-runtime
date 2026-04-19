#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sched.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <signal.h>
#include <sys/mount.h>
#include <sys/stat.h>
#include <fcntl.h>

#define SOCKET_PATH "/tmp/engine_socket"
#define STACK_SIZE (1024 * 1024)

typedef struct {
    char id[32];
    pid_t pid;
    int running;
} container;

container containers[10];
int count = 0;

/* ================= CONTAINER ================= */
int container_func(void *arg) {
    char *rootfs = (char *)arg;

    chroot(rootfs);
    chdir("/");

    mkdir("/proc", 0555);
    mount("proc", "/proc", "proc", 0, NULL);

    // Logging setup
    int fd = open("/log.txt", O_CREAT | O_WRONLY | O_APPEND, 0644);
    dup2(fd, 1);
    dup2(fd, 2);
    close(fd);

    execl("/bin/sh", "sh", NULL);

    perror("exec failed");
    return 1;
}

/* ================= START ================= */
void start_container(char *id, char *rootfs) {
    char *stack = malloc(STACK_SIZE);
    char *stackTop = stack + STACK_SIZE;

    pid_t pid = clone(container_func, stackTop,
        CLONE_NEWPID | CLONE_NEWUTS | CLONE_NEWNS | SIGCHLD,
        rootfs);

    if (pid < 0) {
        perror("clone failed");
        return;
    }

    strcpy(containers[count].id, id);
    containers[count].pid = pid;
    containers[count].running = 1;
    count++;

    printf("Started %s PID %d\n", id, pid);
}

/* ================= LIST ================= */
void list_containers() {
    for (int i = 0; i < count; i++) {
        printf("%s\tPID:%d\t%s\n",
            containers[i].id,
            containers[i].pid,
            containers[i].running ? "RUNNING" : "STOPPED");
    }
}

/* ================= STOP ================= */
void stop_container(char *id) {
    for (int i = 0; i < count; i++) {
        if (strcmp(containers[i].id, id) == 0) {
            kill(containers[i].pid, SIGKILL);
            containers[i].running = 0;
            printf("Stopped %s\n", id);
        }
    }
}

/* ================= SUPERVISOR ================= */
void supervisor() {
    int server_fd, client_fd;
    struct sockaddr_un addr;
    char buffer[256];

    unlink(SOCKET_PATH);

    server_fd = socket(AF_UNIX, SOCK_STREAM, 0);

    addr.sun_family = AF_UNIX;
    strcpy(addr.sun_path, SOCKET_PATH);

    bind(server_fd, (struct sockaddr*)&addr, sizeof(addr));
    listen(server_fd, 5);

    printf("Supervisor running...\n");

    while (1) {
        client_fd = accept(server_fd, NULL, NULL);

        memset(buffer, 0, sizeof(buffer));
        read(client_fd, buffer, sizeof(buffer));

        char cmd[20], id[20], rootfs[100];

        sscanf(buffer, "%s %s %s", cmd, id, rootfs);

        if (strcmp(cmd, "start") == 0) {
            start_container(id, rootfs);
        }
        else if (strcmp(cmd, "ps") == 0) {
            list_containers();
        }
        else if (strcmp(cmd, "stop") == 0) {
            stop_container(id);
        }

        close(client_fd);
    }
}

/* ================= CLIENT ================= */
void send_cmd(char *msg) {
    int sock;
    struct sockaddr_un addr;

    sock = socket(AF_UNIX, SOCK_STREAM, 0);

    addr.sun_family = AF_UNIX;
    strcpy(addr.sun_path, SOCKET_PATH);

    connect(sock, (struct sockaddr*)&addr, sizeof(addr));

    write(sock, msg, strlen(msg));

    close(sock);
}

/* ================= MAIN ================= */
int main(int argc, char *argv[]) {

    if (argc < 2) return 0;

    if (strcmp(argv[1], "supervisor") == 0) {
        supervisor();
    }
    else if (strcmp(argv[1], "start") == 0) {
        char msg[200];
        sprintf(msg, "start %s %s", argv[2], argv[3]);
        send_cmd(msg);
    }
    else if (strcmp(argv[1], "ps") == 0) {
        send_cmd("ps");
    }
    else if (strcmp(argv[1], "stop") == 0) {
        char msg[100];
        sprintf(msg, "stop %s", argv[2]);
        send_cmd(msg);
    }
    else if (strcmp(argv[1], "logs") == 0) {
        char path[100];
        sprintf(path, "./rootfs-%s/log.txt", argv[2]);

        char cmd[200];
        sprintf(cmd, "cat %s", path);

        system(cmd);
    }

    return 0;
}
