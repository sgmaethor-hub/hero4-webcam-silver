// SPDX-License-Identifier: GPL-2.0
/* Emulation only. Keep the camera app from connecting to a host HTTP service. */
#include <sys/socket.h>
#include <errno.h>
#include <stdio.h>
int bind(int fd, const struct sockaddr *a, socklen_t len) {
    (void)fd; (void)a; (void)len;
    errno = EADDRNOTAVAIL;
    return -1;
}
