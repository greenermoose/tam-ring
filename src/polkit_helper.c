/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "polkit_helper.h"
#include "secret.h"

#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <sys/wait.h>
#include <unistd.h>

#define HELPER_LINE_MAX 4096

struct ring_polkit_helper {
	tam_loop_t *loop;
	struct ring_polkit_helper_cbs cbs;
	void *data;
	int read_fd;
	int write_fd;
	pid_t child_pid;
	char buf[HELPER_LINE_MAX];
	size_t len;
	bool completed;
	bool in_cb;
	bool destroy_pending;
};

static int write_all(int fd, const char *buf, size_t len)
{
	size_t off = 0;
	while (off < len) {
		ssize_t n = write(fd, buf + off, len - off);
		if (n < 0) {
			if (errno == EINTR)
				continue;
			return -1;
		}
		if (n == 0)
			return -1;
		off += (size_t)n;
	}
	return 0;
}

static int write_line(int fd, const char *line)
{
	size_t n = strlen(line);
	if (write_all(fd, line, n) < 0)
		return -1;
	return write_all(fd, "\n", 1);
}

static void close_fds_and_reap(struct ring_polkit_helper *h)
{
	if (h->read_fd >= 0) {
		tam_loop_unwatch(h->loop, h->read_fd);
		close(h->read_fd);
		if (h->write_fd == h->read_fd)
			h->write_fd = -1;
		h->read_fd = -1;
	}
	if (h->write_fd >= 0) {
		close(h->write_fd);
		h->write_fd = -1;
	}
	if (h->child_pid > 0) {
		if (!h->completed)
			kill(h->child_pid, SIGTERM);
		int status = 0;
		pid_t r;
		do {
			r = waitpid(h->child_pid, &status, WNOHANG);
		} while (r < 0 && errno == EINTR);
		if (r == 0) {
			/* Reap asynchronously or wait briefly so we don't leave a zombie. */
			do {
				r = waitpid(h->child_pid, &status, 0);
			} while (r < 0 && errno == EINTR);
		}
		h->child_pid = -1;
	}
}

static void finish_destroy(struct ring_polkit_helper *h)
{
	close_fds_and_reap(h);
	ring_wipe(h->buf, sizeof h->buf);
	free(h);
}

static const char *strip_prefix(const char *line, const char *prefix)
{
	size_t plen = strlen(prefix);
	if (strncmp(line, prefix, plen) != 0)
		return NULL;
	const char *rest = line + plen;
	if (*rest == '\0')
		return rest;
	if (*rest == ' ')
		return rest + 1;
	return NULL;
}

static void dispatch_line(struct ring_polkit_helper *h, const char *line)
{
	if (h->completed || h->destroy_pending)
		return;

	const char *arg;
	if ((arg = strip_prefix(line, "PAM_PROMPT_ECHO_OFF")) != NULL) {
		if (h->cbs.on_prompt)
			h->cbs.on_prompt(*arg ? arg : "Password:", true, h->data);
	} else if ((arg = strip_prefix(line, "PAM_PROMPT_ECHO_ON")) != NULL) {
		if (h->cbs.on_prompt)
			h->cbs.on_prompt(*arg ? arg : "Response:", false, h->data);
	} else if ((arg = strip_prefix(line, "PAM_ERROR_MSG")) != NULL) {
		if (h->cbs.on_error)
			h->cbs.on_error(arg, h->data);
	} else if ((arg = strip_prefix(line, "PAM_TEXT_INFO")) != NULL) {
		if (h->cbs.on_info)
			h->cbs.on_info(arg, h->data);
	} else if (strcmp(line, "SUCCESS") == 0) {
		h->completed = true;
		close_fds_and_reap(h);
		if (h->cbs.on_complete)
			h->cbs.on_complete(true, h->data);
	} else if (strcmp(line, "FAILURE") == 0) {
		h->completed = true;
		close_fds_and_reap(h);
		if (h->cbs.on_complete)
			h->cbs.on_complete(false, h->data);
	}
}

static void on_readable(int fd, unsigned events, void *data)
{
	(void)events;
	struct ring_polkit_helper *h = data;
	h->in_cb = true;

	for (;;) {
		if (h->completed || h->destroy_pending)
			break;
		if (h->len >= sizeof(h->buf) - 1) {
			/* Overlong line: terminate cleanly as failure. */
			h->completed = true;
			close_fds_and_reap(h);
			if (h->cbs.on_complete)
				h->cbs.on_complete(false, h->data);
			break;
		}
		ssize_t n = read(fd, h->buf + h->len, sizeof(h->buf) - 1 - h->len);
		if (n < 0) {
			if (errno == EINTR)
				continue;
			if (errno == EAGAIN || errno == EWOULDBLOCK)
				break;
			h->completed = true;
			close_fds_and_reap(h);
			if (h->cbs.on_complete)
				h->cbs.on_complete(false, h->data);
			break;
		}
		if (n == 0) {
			if (!h->completed) {
				if (h->len > 0) {
					h->buf[h->len] = '\0';
					dispatch_line(h, h->buf);
					h->len = 0;
				}
				if (!h->completed && !h->destroy_pending) {
					h->completed = true;
					close_fds_and_reap(h);
					if (h->cbs.on_complete)
						h->cbs.on_complete(false, h->data);
				}
			}
			break;
		}
		h->len += (size_t)n;
		size_t start = 0;
		for (size_t i = 0; i < h->len; i++) {
			if (h->buf[i] == '\n') {
				size_t end = i;
				if (end > start && h->buf[end - 1] == '\r')
					end--;
				h->buf[end] = '\0';
				dispatch_line(h, h->buf + start);
				start = i + 1;
				if (h->completed || h->destroy_pending)
					break;
			}
		}
		if (start > 0 && start < h->len) {
			memmove(h->buf, h->buf + start, h->len - start);
			h->len -= start;
		} else if (start >= h->len) {
			h->len = 0;
		}
	}

	h->in_cb = false;
	if (h->destroy_pending)
		finish_destroy(h);
}

static int connect_socket_helper(const char *socket_path,
                                 const char *username,
                                 const char *cookie)
{
	struct sockaddr_un addr;
	memset(&addr, 0, sizeof addr);
	addr.sun_family = AF_UNIX;
	if (strlen(socket_path) >= sizeof(addr.sun_path)) {
		errno = ENAMETOOLONG;
		return -1;
	}
	strcpy(addr.sun_path, socket_path);

	int fd = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
	if (fd < 0)
		return -1;
	if (connect(fd, (struct sockaddr *)&addr, sizeof addr) < 0) {
		int saved = errno;
		close(fd);
		errno = saved;
		return -1;
	}
	/* polkit-agent-helper-1 --socket-activated reads username then cookie. */
	if (write_line(fd, username) < 0 || write_line(fd, cookie) < 0) {
		int saved = errno;
		close(fd);
		errno = saved;
		return -1;
	}
	return fd;
}

static int spawn_setuid_helper(const char *helper_path,
                               const char *username,
                               const char *cookie,
                               int *out_read_fd,
                               int *out_write_fd,
                               pid_t *out_pid)
{
	int to_child[2] = { -1, -1 };
	int from_child[2] = { -1, -1 };
	if (pipe(to_child) < 0)
		return -1;
	if (pipe(from_child) < 0) {
		close(to_child[0]);
		close(to_child[1]);
		return -1;
	}

	pid_t pid = fork();
	if (pid < 0) {
		close(to_child[0]);
		close(to_child[1]);
		close(from_child[0]);
		close(from_child[1]);
		return -1;
	}
	if (pid == 0) {
		dup2(to_child[0], STDIN_FILENO);
		dup2(from_child[1], STDOUT_FILENO);
		close(to_child[0]);
		close(to_child[1]);
		close(from_child[0]);
		close(from_child[1]);
		char *const argv[] = {
			(char *)helper_path,
			(char *)username,
			NULL
		};
		execv(helper_path, argv);
		_exit(127);
	}

	close(to_child[0]);
	close(from_child[1]);
	fcntl(to_child[1], F_SETFD, FD_CLOEXEC);
	fcntl(from_child[0], F_SETFD, FD_CLOEXEC);

	if (write_line(to_child[1], cookie) < 0) {
		close(to_child[1]);
		close(from_child[0]);
		kill(pid, SIGTERM);
		waitpid(pid, NULL, 0);
		return -1;
	}

	*out_read_fd = from_child[0];
	*out_write_fd = to_child[1];
	*out_pid = pid;
	return 0;
}

struct ring_polkit_helper *ring_polkit_helper_start(
	tam_loop_t *loop,
	const char *socket_path,
	const char *helper_path,
	const char *username,
	const char *cookie,
	const struct ring_polkit_helper_cbs *cbs,
	void *data)
{
	if (!loop || !username || !*username || !cookie || !*cookie || !cbs) {
		errno = EINVAL;
		return NULL;
	}
	if (!socket_path)
		socket_path = RING_POLKIT_DEFAULT_SOCKET;
	if (!helper_path)
		helper_path = RING_POLKIT_DEFAULT_HELPER;

	int read_fd = -1;
	int write_fd = -1;
	pid_t child_pid = -1;

	int sfd = connect_socket_helper(socket_path, username, cookie);
	if (sfd >= 0) {
		read_fd = sfd;
		write_fd = sfd;
	} else if (errno == ENOENT || errno == ECONNREFUSED || errno == EACCES) {
		if (spawn_setuid_helper(helper_path, username, cookie,
		                        &read_fd, &write_fd, &child_pid) < 0)
			return NULL;
	} else {
		return NULL;
	}

	int flags = fcntl(read_fd, F_GETFL, 0);
	if (flags < 0 || fcntl(read_fd, F_SETFL, flags | O_NONBLOCK) < 0) {
		close(read_fd);
		if (write_fd != read_fd && write_fd >= 0)
			close(write_fd);
		if (child_pid > 0) {
			kill(child_pid, SIGTERM);
			waitpid(child_pid, NULL, 0);
		}
		return NULL;
	}

	struct ring_polkit_helper *h = calloc(1, sizeof *h);
	if (!h) {
		close(read_fd);
		if (write_fd != read_fd && write_fd >= 0)
			close(write_fd);
		if (child_pid > 0) {
			kill(child_pid, SIGTERM);
			waitpid(child_pid, NULL, 0);
		}
		return NULL;
	}
	h->loop = loop;
	h->cbs = *cbs;
	h->data = data;
	h->read_fd = read_fd;
	h->write_fd = write_fd;
	h->child_pid = child_pid;

	if (tam_loop_watch(loop, read_fd, TAM_FD_READ, on_readable, h) != 0) {
		finish_destroy(h);
		return NULL;
	}
	return h;
}

int ring_polkit_helper_respond(struct ring_polkit_helper *h,
                               const char *response)
{
	if (!h || h->write_fd < 0 || h->completed || !response)
		return -1;
	return write_line(h->write_fd, response);
}

void ring_polkit_helper_free(struct ring_polkit_helper *h)
{
	if (!h)
		return;
	if (h->in_cb) {
		h->destroy_pending = true;
		return;
	}
	finish_destroy(h);
}
