#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <arpa/inet.h>
#include <sys/stat.h>

#define REQUEST_BUF_SIZE 4096
#define FILE_BUF_SIZE    4096
#define PATH_BUF_SIZE    1024

static int parse_port(int argc, char *argv[]) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <port>\n", argv[0]);
        exit(1);
    }
    int port = (int)strtol(argv[1], NULL, 10);
    if (port <= 0 || port > 65535) {
        fprintf(stderr, "Invalid port: %s\n", argv[1]);
        exit(1);
    }
    return port;
}

static int setup_socket(int port) {
    int server_fd = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (server_fd < 0) { perror("socket"); exit(1); }

    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(port);

    if (bind(server_fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        perror("bind"); exit(1);
    }
    if (listen(server_fd, 16) < 0) {
        perror("listen"); exit(1);
    }
    return server_fd;
}

static const char *get_content_type(const char *path) {
    const char *ext = strrchr(path, '.');
    if (!ext) return "application/octet-stream";
    if (strcmp(ext, ".html") == 0 || strcmp(ext, ".htm") == 0) return "text/html";
    if (strcmp(ext, ".txt")  == 0) return "text/plain";
    if (strcmp(ext, ".css")  == 0) return "text/css";
    if (strcmp(ext, ".js")   == 0) return "application/javascript";
    if (strcmp(ext, ".json") == 0) return "application/json";
    if (strcmp(ext, ".jpg")  == 0 || strcmp(ext, ".jpeg") == 0) return "image/jpeg";
    if (strcmp(ext, ".png")  == 0) return "image/png";
    if (strcmp(ext, ".gif")  == 0) return "image/gif";
    if (strcmp(ext, ".pdf")  == 0) return "application/pdf";
    return "application/octet-stream";
}

static void send_status(int client_fd, int code, const char *reason) {
    char body[64];
    int body_len = snprintf(body, sizeof(body), "%d %s", code, reason);

    char header[256];
    int header_len = snprintf(header, sizeof(header),
        "HTTP/1.1 %d %s\r\n"
        "Content-Length: %d\r\n"
        "Content-Type: text/plain\r\n"
        "Connection: close\r\n"
        "\r\n",
        code, reason, body_len);

    send(client_fd, header, header_len, 0);
    send(client_fd, body, body_len, 0);
    printf("[%d] %s\n", code, reason);
}

static void send_file(int client_fd, const char *path) {
    struct stat st;
    if (stat(path, &st) < 0 || !S_ISREG(st.st_mode)) {
        send_status(client_fd, 404, "Not Found");
        return;
    }
    int fd = open(path, O_RDONLY);
    if (fd < 0) {
        send_status(client_fd, 404, "Not Found");
        return;
    }

    char header[256];
    int header_len = snprintf(header, sizeof(header),
        "HTTP/1.1 200 OK\r\n"
        "Content-Length: %ld\r\n"
        "Content-Type: %s\r\n"
        "Connection: close\r\n"
        "\r\n",
        (long)st.st_size, get_content_type(path));
    send(client_fd, header, header_len, 0);

    char buf[FILE_BUF_SIZE];
    ssize_t n;
    while ((n = read(fd, buf, sizeof(buf))) > 0) {
        send(client_fd, buf, n, 0);
    }
    close(fd);
    printf("[200] OK %s (%ld bytes)\n", path, (long)st.st_size);
}

static void resolve_path(char *path, size_t size) {
    struct stat st;
    size_t len = strlen(path);
    if (len > 0 && path[len - 1] == '/') {
        snprintf(path + len, size - len, "index.html");
        len = strlen(path);
    }
    if (stat(path, &st) == 0 && S_ISDIR(st.st_mode)) {
        if (len + 12 < size)
            snprintf(path + len, size - len, "/index.html");
    }
}

static void handle_request(int client_fd) {
    char buf[REQUEST_BUF_SIZE];
    ssize_t n = recv(client_fd, buf, sizeof(buf) - 1, 0);
    if (n <= 0) {
        close(client_fd);
        return;
    }
    buf[n] = '\0';

    char method[16], uri[PATH_BUF_SIZE];
    if (sscanf(buf, "%15s %1023s", method, uri) != 2) {
        send_status(client_fd, 400, "Bad Request");
        close(client_fd);
        return;
    }

    printf("Request: %s %s\n", method, uri);

    if (strcmp(method, "GET") != 0) {
        send_status(client_fd, 405, "Method Not Allowed");
        close(client_fd);
        return;
    }
    if (strstr(uri, "..")) {
        send_status(client_fd, 403, "Forbidden");
        close(client_fd);
        return;
    }

    char path[PATH_BUF_SIZE + 2];
    if (strcmp(uri, "/") == 0)
        snprintf(path, sizeof(path), "./wwwroot/index.html");
    else
        snprintf(path, sizeof(path), ".%s", uri);

    resolve_path(path, sizeof(path));
    send_file(client_fd, path);
    close(client_fd);
}

int main(int argc, char *argv[]) {
    int port = parse_port(argc, argv);
    int server_fd = setup_socket(port);
    printf("Server started, listening on port %d\n", port);
    fflush(stdout);

    for (;;) {
        int client_fd = accept(server_fd, NULL, NULL);
        if (client_fd < 0) {
            perror("accept");
            continue;
        }
        handle_request(client_fd);
    }

    close(server_fd);
    return 0;
}
