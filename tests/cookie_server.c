/*
 * A web page for browser_store.sh. /set gives the browser a cookie; every
 * page says whether the browser sent it back. Listens on 127.0.0.1:PORT.
 */
#include <arpa/inet.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

int main(int argc, char **argv)
{
	int s = socket(AF_INET, SOCK_STREAM, 0), on = 1;
	struct sockaddr_in a = { .sin_family = AF_INET };

	a.sin_port = htons((unsigned short)atoi(argc == 2 ? argv[1] : "8000"));
	a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
	setsockopt(s, SOL_SOCKET, SO_REUSEADDR, &on, sizeof on);
	if (bind(s, (struct sockaddr *)&a, sizeof a) || listen(s, 32)) {
		perror("cookie_server");
		return 1;
	}
	signal(SIGCHLD, SIG_IGN);
	for (;;) {
		char in[8192] = "", page[128], out[512];
		int c = accept(s, NULL, NULL), n;

		if (c < 0)
			continue;
		/* Browsers open spare connections and send nothing on them. */
		if (fork() != 0) {
			close(c);
			continue;
		}
		if (read(c, in, sizeof in - 1) > 0) {
			n = snprintf(page, sizeof page, "<p>COOKIE %s</p><form><input name=u><input type=password name=p></form>",
				strstr(in, "tamtest=hello") ? "KEPT" : "ABSENT");
			n = snprintf(out, sizeof out, "HTTP/1.1 200 OK\r\nContent-Type: text/html\r\n%s"
				"Content-Length: %d\r\nConnection: close\r\n\r\n%s",
				strstr(in, "GET /set") ? "Set-Cookie: tamtest=hello; Max-Age=86400; Path=/\r\n" : "",
				n, page);
			if (write(c, out, (size_t)n) != n)
				perror("cookie_server");
		}
		return 0;
	}
}
