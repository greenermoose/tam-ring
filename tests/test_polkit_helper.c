/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "polkit_helper.h"

#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <tam_loop.h>
#include <unistd.h>

struct mock_state {
	tam_loop_t *loop;
	int listen_fd;
	int conn_fd;
	int stage;
	char recv_buf[512];
	size_t recv_len;
	int got_info;
	int got_error;
	int got_prompt;
	int got_complete;
	bool last_echo_off;
	bool last_authorized;
	char last_prompt[128];
	char last_info[128];
	char last_error[128];
	struct ring_polkit_helper *helper;
	const char *password_to_send;
};

static void send_str(int fd, const char *s)
{
	size_t n = strlen(s);
	ssize_t r = write(fd, s, n);
	assert(r == (ssize_t)n);
}

static void on_mock_client_read(int fd, unsigned events, void *data)
{
	(void)events;
	struct mock_state *st = data;
	ssize_t n = read(fd, st->recv_buf + st->recv_len,
	                 sizeof(st->recv_buf) - 1 - st->recv_len);
	if (n <= 0) {
		tam_loop_unwatch(st->loop, fd);
		close(fd);
		st->conn_fd = -1;
		return;
	}
	st->recv_len += (size_t)n;
	st->recv_buf[st->recv_len] = '\0';

	if (st->stage == 0) {
		/* Expect "fred\ncookie-123\n" */
		char *nl1 = strchr(st->recv_buf, '\n');
		if (!nl1)
			return;
		char *nl2 = strchr(nl1 + 1, '\n');
		if (!nl2)
			return;
		*nl1 = '\0';
		*nl2 = '\0';
		assert(strcmp(st->recv_buf, "fred") == 0);
		assert(strcmp(nl1 + 1, "cookie-123") == 0);
		st->recv_len = 0;
		st->stage = 1;
		send_str(fd, "PAM_TEXT_INFO Touch security key\n"
		             "PAM_PROMPT_ECHO_OFF Password:\n");
	} else if (st->stage == 1) {
		char *nl = strchr(st->recv_buf, '\n');
		if (!nl)
			return;
		*nl = '\0';
		st->stage = 2;
		if (strcmp(st->recv_buf, "s3cret") == 0) {
			send_str(fd, "SUCCESS\n");
		} else {
			send_str(fd, "PAM_ERROR_MSG Wrong password\nFAILURE\n");
		}
		tam_loop_unwatch(st->loop, fd);
		close(fd);
		st->conn_fd = -1;
	}
}

static void on_mock_accept(int fd, unsigned events, void *data)
{
	(void)events;
	struct mock_state *st = data;
	int cfd = accept(fd, NULL, NULL);
	if (cfd < 0)
		return;
	fcntl(cfd, F_SETFL, O_NONBLOCK);
	st->conn_fd = cfd;
	st->stage = 0;
	st->recv_len = 0;
	assert(tam_loop_watch(st->loop, cfd, TAM_FD_READ, on_mock_client_read, st) == 0);
}

static void cb_prompt(const char *prompt, bool echo_off, void *data)
{
	struct mock_state *st = data;
	st->got_prompt++;
	st->last_echo_off = echo_off;
	snprintf(st->last_prompt, sizeof st->last_prompt, "%s", prompt);
	assert(ring_polkit_helper_respond(st->helper, st->password_to_send) == 0);
}

static void cb_info(const char *msg, void *data)
{
	struct mock_state *st = data;
	st->got_info++;
	snprintf(st->last_info, sizeof st->last_info, "%s", msg);
}

static void cb_error(const char *msg, void *data)
{
	struct mock_state *st = data;
	st->got_error++;
	snprintf(st->last_error, sizeof st->last_error, "%s", msg);
}

static void cb_complete(bool authorized, void *data)
{
	struct mock_state *st = data;
	st->got_complete++;
	st->last_authorized = authorized;
	/* Verify freeing inside callback is safe under ASan. */
	ring_polkit_helper_free(st->helper);
	st->helper = NULL;
}

static void run_case(const char *sock_path, const char *password,
                     bool expect_ok, int expect_err)
{
	struct mock_state st;
	memset(&st, 0, sizeof st);
	st.loop = tam_loop_new();
	st.conn_fd = -1;
	st.password_to_send = password;

	unlink(sock_path);
	st.listen_fd = socket(AF_UNIX, SOCK_STREAM | SOCK_NONBLOCK | SOCK_CLOEXEC, 0);
	assert(st.listen_fd >= 0);
	struct sockaddr_un addr;
	memset(&addr, 0, sizeof addr);
	addr.sun_family = AF_UNIX;
	strcpy(addr.sun_path, sock_path);
	assert(bind(st.listen_fd, (struct sockaddr *)&addr, sizeof addr) == 0);
	assert(listen(st.listen_fd, 4) == 0);
	assert(tam_loop_watch(st.loop, st.listen_fd, TAM_FD_READ, on_mock_accept, &st) == 0);

	struct ring_polkit_helper_cbs cbs = {
		.on_prompt = cb_prompt,
		.on_info = cb_info,
		.on_error = cb_error,
		.on_complete = cb_complete,
	};
	st.helper = ring_polkit_helper_start(
		st.loop, sock_path, "/nonexistent", "fred", "cookie-123", &cbs, &st);
	assert(st.helper != NULL);

	for (int i = 0; i < 200 && st.got_complete == 0; i++)
		assert(tam_loop_iterate(st.loop, 10) == 0);

	assert(st.got_info == 1);
	assert(strcmp(st.last_info, "Touch security key") == 0);
	assert(st.got_prompt == 1);
	assert(st.last_echo_off == true);
	assert(strcmp(st.last_prompt, "Password:") == 0);
	assert(st.got_error == expect_err);
	assert(st.got_complete == 1);
	assert(st.last_authorized == expect_ok);
	assert(st.helper == NULL);

	if (st.conn_fd >= 0) {
		tam_loop_unwatch(st.loop, st.conn_fd);
		close(st.conn_fd);
	}
	tam_loop_unwatch(st.loop, st.listen_fd);
	close(st.listen_fd);
	unlink(sock_path);
	tam_loop_free(st.loop);
}

int main(void)
{
	char tmpl[] = "/tmp/tam-ring-polkit-test-XXXXXX";
	char *dir = mkdtemp(tmpl);
	assert(dir != NULL);
	char sock_path[256];
	snprintf(sock_path, sizeof sock_path, "%s/helper.sock", dir);

	run_case(sock_path, "wrong", false, 1);
	run_case(sock_path, "s3cret", true, 0);

	rmdir(dir);
	return 0;
}
