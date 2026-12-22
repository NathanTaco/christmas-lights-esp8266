// The same interface over ordinary sockets, one request per connection.
#pragma once
#include <arpa/inet.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#include <map>
#include <vector>
#include "Arduino.h"
#define CONTENT_LENGTH_UNKNOWN ((size_t)-1)
enum HTTPMethod { HTTP_GET, HTTP_POST };
enum HTTPUploadStatus { UPLOAD_FILE_START, UPLOAD_FILE_WRITE, UPLOAD_FILE_END, UPLOAD_FILE_ABORTED };
struct HTTPUpload { HTTPUploadStatus status; uint8_t *buf; size_t currentSize; };
class ESP8266WebServer {
 public:
  explicit ESP8266WebServer(int) {}
  using Handler = std::function<void()>;
  void on(const char *url, HTTPMethod method, Handler done, Handler part = nullptr) { routes.push_back({url, method, done, part}); }
  void onNotFound(Handler handler) { missing = handler; }
  template <typename... T> void collectHeaders(T...) {}
  void begin() {
    listener = socket(AF_INET, SOCK_STREAM, 0);
    int yes = 1;
    setsockopt(listener, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));
    sockaddr_in at{};
    at.sin_family = AF_INET;
    at.sin_port = htons(getenv("PORT") ? atoi(getenv("PORT")) : 8266);
    at.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (bind(listener, (sockaddr *)&at, sizeof(at))) { perror("bind"); exit(1); }
    listen(listener, 16);
    fcntl(listener, F_SETFL, O_NONBLOCK);
  }
  bool hasArg(const char *name) { return args.count(name); }
  String arg(const char *name) { return args.count(name) ? String(args[name]) : String(); }
  String header(const char *name) { return headers.count(lower(name)) ? String(headers[lower(name)]) : String(); }
  HTTPUpload &upload() { return piece; }
  void sendHeader(const char *k, const char *v) { extra += std::string(k) + ": " + v + "\r\n"; }
  void send(int code, const char *type, const std::string &body) {
    if (pieces) { whole = body; wholeType = type; return; }
    std::string all = "HTTP/1.1 " + std::to_string(code) + " X\r\nContent-Type: " + type + "\r\nContent-Length: " +
                      std::to_string(body.size()) + "\r\nConnection: close\r\n" + extra + "\r\n" + body;
    for (size_t at = 0; at < all.size();) {
      const ssize_t n = ::write(client, all.data() + at, all.size() - at);
      if (n <= 0) break;
      at += n;
    }
  }
  // Pieces of unknown total length are collected and sent at the end.
  void setContentLength(size_t) { pieces = true; }
  void sendContent(const std::string &part) {
    if (!part.empty()) { whole += part; return; }
    pieces = false;
    send(200, wholeType.c_str(), whole);
  }
  void send_P(int code, const char *type, const char *body, size_t size) { send(code, type, std::string(body, size)); }
  void handleClient() {
    client = accept(listener, nullptr, nullptr);
    if (client < 0) return;
    fcntl(client, F_SETFL, 0);
    timeval wait{0, 300000};
    setsockopt(client, SOL_SOCKET, SO_RCVTIMEO, &wait, sizeof(wait));
    int yes = 1;
    setsockopt(client, SOL_SOCKET, SO_NOSIGPIPE, &yes, sizeof(yes));
    std::string q;
    char buffer[65536];
    size_t head = std::string::npos, need = 0;
    while (head == std::string::npos || q.size() < head + 4 + need) {
      const ssize_t n = ::read(client, buffer, sizeof(buffer));
      if (n <= 0) break;
      q.append(buffer, n);
      if (head == std::string::npos && (head = q.find("\r\n\r\n")) != std::string::npos) {
        readHeaders(q.substr(0, head));
        need = headers.count("content-length") ? atol(headers["content-length"].c_str()) : 0;
      }
    }
    if (head != std::string::npos) serve(q, q.substr(head + 4));
    ::close(client);
  }

 private:
  struct Route { std::string url; HTTPMethod method; Handler done, part; };
  std::vector<Route> routes;
  Handler missing;
  std::map<std::string, std::string> args, headers;
  std::string extra, whole, wholeType;
  bool pieces = false;
  HTTPUpload piece{};
  int listener = -1, client = -1;

  static std::string lower(std::string s) { for (char &c : s) c = tolower(c); return s; }
  void readHeaders(const std::string &text) {
    headers.clear();
    for (size_t at = text.find("\r\n"); at != std::string::npos;) {
      const size_t end = text.find("\r\n", at + 2);
      const std::string line = text.substr(at + 2, end == std::string::npos ? end : end - at - 2);
      const size_t colon = line.find(": ");
      if (colon != std::string::npos) headers[lower(line.substr(0, colon))] = line.substr(colon + 2);
      at = end;
    }
  }
  static std::string decode(const std::string &s) {
    std::string out;
    for (size_t i = 0; i < s.size(); i++) {
      if (s[i] == '+') out += ' ';
      else if (s[i] == '%' && i + 2 < s.size()) { out += (char)strtol(s.substr(i + 1, 2).c_str(), nullptr, 16); i += 2; }
      else out += s[i];
    }
    return out;
  }
  void serve(const std::string &q, std::string body) {
    args.clear();
    extra.clear();
    const HTTPMethod method = q.rfind("POST", 0) == 0 ? HTTP_POST : HTTP_GET;
    const size_t from = q.find(' ') + 1;
    const std::string url = q.substr(from, q.find(' ', from) - from);
    for (Route &route : routes) {
      if (route.url != url || route.method != method) continue;
      if (route.part) {
        const std::string type = headers["content-type"];
        const std::string mark = "\r\n--" + type.substr(type.find("boundary=") + 9);
        const size_t start = body.find("\r\n\r\n") + 4;
        std::string file = body.substr(start, body.find(mark, start) - start);
        piece = {UPLOAD_FILE_START, nullptr, 0};
        route.part();
        for (size_t at = 0; at < file.size(); at += 2048) {
          piece = {UPLOAD_FILE_WRITE, (uint8_t *)file.data() + at, min<size_t>(2048, file.size() - at)};
          route.part();
        }
        piece = {UPLOAD_FILE_END, nullptr, 0};
        route.part();
      } else {
        for (size_t at = 0; at < body.size();) {
          size_t end = body.find('&', at);
          if (end == std::string::npos) end = body.size();
          const std::string pair = body.substr(at, end - at);
          const size_t equals = pair.find('=');
          if (equals != std::string::npos) args[decode(pair.substr(0, equals))] = decode(pair.substr(equals + 1));
          at = end + 1;
        }
      }
      return route.done();
    }
    missing();
  }
};
