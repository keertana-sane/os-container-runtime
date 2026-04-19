# Multi-Container Runtime Project

## 1. Team Information

* Name: Keertana, Anvi

---

## 2. Build, Load and Run Instructions

### Setup

```bash
sudo apt update
sudo apt install -y build-essential linux-headers-$(uname -r)
```

### Build

```bash
make
```

### Root Filesystem Setup (ARM)

```bash
mkdir rootfs-base
cd rootfs-base
wget https://dl-cdn.alpinelinux.org/alpine/v3.20/releases/aarch64/alpine-minirootfs-3.20.3-aarch64.tar.gz
tar -xzf alpine-minirootfs-3.20.3-aarch64.tar.gz
cd ..

cp -a rootfs-base rootfs-alpha
cp -a rootfs-base rootfs-beta
```

### Run Supervisor

```bash
sudo ./engine supervisor
```

### Start Containers

```bash
sudo ./engine start alpha ./rootfs-alpha
sudo ./engine start beta ./rootfs-beta
```

### List Containers

```bash
sudo ./engine ps
```

### View Logs

```bash
sudo ./engine logs alpha
```

### Stop Containers

```bash
sudo ./engine stop alpha
sudo ./engine stop beta
```

---

## Kernel Module

### Load

```bash
sudo insmod monitor.ko
sudo dmesg | tail
```

### Unload

```bash
sudo rmmod monitor
```

---

## 3. Features Implemented

* Multi-container runtime using `clone()`
* PID, UTS, and mount namespace isolation
* Supervisor process managing multiple containers
* CLI commands: start, ps, stop, logs
* IPC using UNIX domain sockets
* Logging of container output to file
* Kernel module integration

---

## 4. Engineering Analysis

### Isolation

Containers use Linux namespaces (PID, UTS, mount) and `chroot` for filesystem isolation.

### Supervisor

A persistent parent process manages container lifecycle and avoids zombie processes.

### IPC

UNIX domain sockets used for communication between CLI and supervisor.

### Logging

Container stdout/stderr redirected to log files.

### Kernel Module

Kernel module demonstrates interaction with kernel space and logging via `printk`.

---

## 5. Design Decisions

* Used `chroot` for simplicity instead of `pivot_root`
* Used UNIX sockets for IPC due to ease of implementation
* Simple logging instead of bounded buffer (tradeoff: simplicity vs robustness)

---

## 6. Scheduler Experiment

Basic multi-container execution observed with equal priority containers.

---

## Conclusion

The project successfully demonstrates a lightweight container runtime with process isolation, IPC, logging, and kernel module interaction.

