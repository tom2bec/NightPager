#include "managers/HttpServer.h"
#include "app/AppEventQueue.h"
#include "app/AlertPayload.h"
#include "base/log.h"

#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <poll.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

#include <string>

namespace {
const char kHttpToken[] = "nightpager-dev";
const int kMaxHeaderBytes = 8192;
const int kMaxBodyBytes = 4096;
const int kIoTimeoutSec = 3;
const int kTitleMaxBytes = 32;
const int kMessageMaxBytes = 256;
const int kDurationMin = 3;
const int kDurationMax = 60;

std::string utf8Truncate(const std::string &text, size_t maxBytes) {
	if (text.size() <= maxBytes) {
		return text;
	}
	size_t end = maxBytes;
	while (end > 0 &&
			(static_cast<unsigned char>(text[end]) & 0xC0) == 0x80) {
		--end;
	}
	return text.substr(0, end);
}

void setSocketTimeouts(int fd) {
	struct timeval tv;
	tv.tv_sec = kIoTimeoutSec;
	tv.tv_usec = 0;
	setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
	setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv));
}

bool headerNameEquals(const char *name, size_t nameLen, const char *expected) {
	const size_t expectedLen = strlen(expected);
	if (nameLen != expectedLen) {
		return false;
	}
	for (size_t i = 0; i < nameLen; ++i) {
		char c = name[i];
		if (c >= 'A' && c <= 'Z') {
			c = static_cast<char>(c - 'A' + 'a');
		}
		if (c != expected[i]) {
			return false;
		}
	}
	return true;
}

std::string trimCopy(const char *start, const char *end) {
	while (start < end && (*start == ' ' || *start == '\t')) {
		++start;
	}
	while (end > start && (end[-1] == ' ' || end[-1] == '\t')) {
		--end;
	}
	return std::string(start, end);
}

int sendAll(int fd, const char *data, size_t len) {
	size_t sent = 0;
	while (sent < len) {
		const ssize_t n = send(fd, data + sent, len - sent, 0);
		if (n < 0) {
			if (errno == EINTR) {
				continue;
			}
			return -1;
		}
		if (n == 0) {
			return -1;
		}
		sent += static_cast<size_t>(n);
	}
	return 0;
}

void sendResponse(int fd, int status, const char *reason, const char *body) {
	char header[256];
	const int bodyLen = static_cast<int>(strlen(body));
	const int headerLen = snprintf(header, sizeof(header),
			"HTTP/1.1 %d %s\r\n"
			"Content-Type: application/json\r\n"
			"Connection: close\r\n"
			"Content-Length: %d\r\n"
			"\r\n",
			status, reason, bodyLen);
	if (headerLen <= 0 || headerLen >= static_cast<int>(sizeof(header))) {
		return;
	}
	if (sendAll(fd, header, static_cast<size_t>(headerLen)) != 0) {
		return;
	}
	sendAll(fd, body, static_cast<size_t>(bodyLen));
}

int recvUntilHeaders(int fd, std::string &out, size_t maxBytes) {
	char chunk[256];
	while (out.find("\r\n\r\n") == std::string::npos) {
		if (out.size() >= maxBytes) {
			return 413;
		}
		const ssize_t n = recv(fd, chunk, sizeof(chunk), 0);
		if (n < 0) {
			if (errno == EINTR) {
				continue;
			}
			return -1;
		}
		if (n == 0) {
			return -1;
		}
		out.append(chunk, static_cast<size_t>(n));
		if (out.size() > maxBytes && out.find("\r\n\r\n") == std::string::npos) {
			return 413;
		}
	}
	return 0;
}

int recvExact(int fd, std::string &out, size_t need) {
	char chunk[256];
	while (out.size() < need) {
		const size_t remain = need - out.size();
		const size_t want = remain < sizeof(chunk) ? remain : sizeof(chunk);
		const ssize_t n = recv(fd, chunk, want, 0);
		if (n < 0) {
			if (errno == EINTR) {
				continue;
			}
			return -1;
		}
		if (n == 0) {
			return -1;
		}
		out.append(chunk, static_cast<size_t>(n));
	}
	return 0;
}

void skipJsonWs(const char *&p, const char *end) {
	while (p < end && (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r')) {
		++p;
	}
}

bool hexValue(char c, int &out) {
	if (c >= '0' && c <= '9') {
		out = c - '0';
		return true;
	}
	if (c >= 'a' && c <= 'f') {
		out = c - 'a' + 10;
		return true;
	}
	if (c >= 'A' && c <= 'F') {
		out = c - 'A' + 10;
		return true;
	}
	return false;
}

bool appendCodepoint(std::string &out, unsigned code) {
	if (code <= 0x7F) {
		out += static_cast<char>(code);
		return true;
	}
	if (code <= 0x7FF) {
		out += static_cast<char>(0xC0 | (code >> 6));
		out += static_cast<char>(0x80 | (code & 0x3F));
		return true;
	}
	if (code <= 0xFFFF) {
		out += static_cast<char>(0xE0 | (code >> 12));
		out += static_cast<char>(0x80 | ((code >> 6) & 0x3F));
		out += static_cast<char>(0x80 | (code & 0x3F));
		return true;
	}
	return false;
}

bool parseJsonString(const char *&p, const char *end, std::string &out) {
	if (p >= end || *p != '"') {
		return false;
	}
	++p;
	out.clear();
	while (p < end) {
		const char c = *p++;
		if (c == '"') {
			return true;
		}
		if (static_cast<unsigned char>(c) < 0x20) {
			return false;
		}
		if (c != '\\') {
			out += c;
			continue;
		}
		if (p >= end) {
			return false;
		}
		const char escaped = *p++;
		switch (escaped) {
		case '"':
		case '\\':
		case '/':
			out += escaped;
			break;
		case 'b':
			out += '\b';
			break;
		case 'f':
			out += '\f';
			break;
		case 'n':
			out += '\n';
			break;
		case 'r':
			out += '\r';
			break;
		case 't':
			out += '\t';
			break;
		case 'u': {
			if (p + 4 > end) {
				return false;
			}
			unsigned code = 0;
			for (int i = 0; i < 4; ++i) {
				int nibble = 0;
				if (!hexValue(*p++, nibble)) {
					return false;
				}
				code = (code << 4) + static_cast<unsigned>(nibble);
			}
			if (!appendCodepoint(out, code)) {
				return false;
			}
			break;
		}
		default:
			return false;
		}
	}
	return false;
}

bool parseJsonInt(const char *&p, const char *end, int &out) {
	if (p >= end) {
		return false;
	}
	char *parsedEnd = NULL;
	const long value = strtol(p, &parsedEnd, 10);
	if (parsedEnd == p || parsedEnd > end) {
		return false;
	}
	if (value < -1000 || value > 1000) {
		return false;
	}
	out = static_cast<int>(value);
	p = parsedEnd;
	return true;
}

bool parseJsonBool(const char *&p, const char *end, bool &out) {
	if (p + 4 <= end && strncmp(p, "true", 4) == 0) {
		out = true;
		p += 4;
		return true;
	}
	if (p + 5 <= end && strncmp(p, "false", 5) == 0) {
		out = false;
		p += 5;
		return true;
	}
	return false;
}

bool skipJsonValue(const char *&p, const char *end) {
	skipJsonWs(p, end);
	if (p >= end) {
		return false;
	}
	if (*p == '"') {
		std::string ignored;
		return parseJsonString(p, end, ignored);
	}
	if (*p == 't' || *p == 'f') {
		bool ignored = false;
		return parseJsonBool(p, end, ignored);
	}
	if (*p == '-' || (*p >= '0' && *p <= '9')) {
		int ignored = 0;
		return parseJsonInt(p, end, ignored);
	}
	if (p + 4 <= end && strncmp(p, "null", 4) == 0) {
		p += 4;
		return true;
	}
	return false;
}

bool parseAlertJson(const std::string &body, AlertPayload &payload) {
	const char *p = body.c_str();
	const char *end = p + body.size();
	skipJsonWs(p, end);
	if (p >= end || *p != '{') {
		return false;
	}
	++p;

	bool hasMessage = false;
	while (true) {
		skipJsonWs(p, end);
		if (p >= end) {
			return false;
		}
		if (*p == '}') {
			++p;
			break;
		}

		std::string key;
		if (!parseJsonString(p, end, key)) {
			return false;
		}
		skipJsonWs(p, end);
		if (p >= end || *p != ':') {
			return false;
		}
		++p;
		skipJsonWs(p, end);

		if (key == "title") {
			std::string title;
			if (!parseJsonString(p, end, title)) {
				return false;
			}
			title = utf8Truncate(title, kTitleMaxBytes);
			if (!title.empty()) {
				payload.title = title;
			}
		} else if (key == "message") {
			if (!parseJsonString(p, end, payload.message)) {
				return false;
			}
			payload.message = utf8Truncate(payload.message, kMessageMaxBytes);
			hasMessage = !payload.message.empty();
		} else if (key == "duration") {
			int duration = 0;
			if (!parseJsonInt(p, end, duration)) {
				return false;
			}
			if (duration < kDurationMin) {
				duration = kDurationMin;
			}
			if (duration > kDurationMax) {
				duration = kDurationMax;
			}
			payload.durationSeconds = duration;
		} else if (key == "sound") {
			if (!parseJsonBool(p, end, payload.sound)) {
				return false;
			}
		} else if (!skipJsonValue(p, end)) {
			return false;
		}

		skipJsonWs(p, end);
		if (p >= end) {
			return false;
		}
		if (*p == ',') {
			++p;
			continue;
		}
		if (*p == '}') {
			++p;
			break;
		}
		return false;
	}

	skipJsonWs(p, end);
	return hasMessage && p == end;
}
}

HttpServer::HttpServer()
	: mThread(0),
	  mListenFd(-1),
	  mWakeReadFd(-1),
	  mWakeWriteFd(-1),
	  mStarted(false),
	  mStop(false) {
}

HttpServer::~HttpServer() {
	stop();
}

HttpServer& HttpServer::getInstance() {
	static HttpServer instance;
	return instance;
}

void HttpServer::closeListen() {
	if (mListenFd >= 0) {
		shutdown(mListenFd, SHUT_RDWR);
		close(mListenFd);
		mListenFd = -1;
	}
}

void HttpServer::wakeThread() {
	if (mWakeWriteFd >= 0) {
		const char byte = 1;
		const ssize_t n = write(mWakeWriteFd, &byte, 1);
		(void)n;
	}
}

void HttpServer::start() {
	if (mStarted) {
		return;
	}

	int wake[2];
	if (pipe(wake) != 0) {
		LOGE_TRACE("NightPager HTTP pipe failed");
		return;
	}
	mWakeReadFd = wake[0];
	mWakeWriteFd = wake[1];

	mListenFd = socket(AF_INET, SOCK_STREAM, 0);
	if (mListenFd < 0) {
		LOGE_TRACE("NightPager HTTP socket failed");
		stop();
		return;
	}

	int reuse = 1;
	setsockopt(mListenFd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));

	struct sockaddr_in addr;
	memset(&addr, 0, sizeof(addr));
	addr.sin_family = AF_INET;
	addr.sin_addr.s_addr = htonl(INADDR_ANY);
	addr.sin_port = htons(static_cast<uint16_t>(kHttpPort));

	if (bind(mListenFd, reinterpret_cast<struct sockaddr *>(&addr), sizeof(addr)) != 0) {
		LOGE_TRACE("NightPager HTTP bind failed");
		stop();
		return;
	}
	if (listen(mListenFd, 4) != 0) {
		LOGE_TRACE("NightPager HTTP listen failed");
		stop();
		return;
	}

	mStop = false;
	if (pthread_create(&mThread, NULL, threadMain, this) != 0) {
		LOGE_TRACE("NightPager HTTP thread failed");
		stop();
		return;
	}

	mStarted = true;
	LOGI_TRACE("NightPager HTTP listening on :%d", kHttpPort);
}

void HttpServer::stop() {
	mStop = true;
	wakeThread();
	closeListen();
	if (mStarted) {
		pthread_join(mThread, NULL);
		mThread = 0;
		mStarted = false;
		LOGI_TRACE("NightPager HTTP stopped");
	}
	if (mWakeReadFd >= 0) {
		close(mWakeReadFd);
		mWakeReadFd = -1;
	}
	if (mWakeWriteFd >= 0) {
		close(mWakeWriteFd);
		mWakeWriteFd = -1;
	}
}

void *HttpServer::threadMain(void *self) {
	static_cast<HttpServer *>(self)->run();
	return NULL;
}

void HttpServer::run() {
	while (!mStop) {
		struct pollfd fds[2];
		memset(fds, 0, sizeof(fds));
		fds[0].fd = mListenFd;
		fds[0].events = POLLIN;
		fds[1].fd = mWakeReadFd;
		fds[1].events = POLLIN;

		const int ready = poll(fds, 2, 1000);
		if (ready < 0) {
			if (errno == EINTR) {
				continue;
			}
			break;
		}
		if (mStop) {
			break;
		}
		if (ready == 0) {
			continue;
		}
		if (fds[1].revents & POLLIN) {
			char drain[8];
			const ssize_t n = read(mWakeReadFd, drain, sizeof(drain));
			(void)n;
			if (mStop) {
				break;
			}
		}
		if (mListenFd < 0 || !(fds[0].revents & POLLIN)) {
			continue;
		}

		const int clientFd = accept(mListenFd, NULL, NULL);
		if (clientFd < 0) {
			if (errno == EINTR || errno == EAGAIN || errno == EWOULDBLOCK) {
				continue;
			}
			if (mStop) {
				break;
			}
			continue;
		}
		setSocketTimeouts(clientFd);
		handleClient(clientFd);
		close(clientFd);
	}
}

void HttpServer::handleClient(int clientFd) {
	std::string raw;
	const int headerStatus = recvUntilHeaders(clientFd, raw, kMaxHeaderBytes);
	if (headerStatus == 413) {
		sendResponse(clientFd, 413, "Payload Too Large", "{\"error\":\"too_large\"}");
		return;
	}
	if (headerStatus != 0) {
		return;
	}

	const size_t headerEnd = raw.find("\r\n\r\n");
	if (headerEnd == std::string::npos) {
		sendResponse(clientFd, 400, "Bad Request", "{\"error\":\"bad_request\"}");
		return;
	}

	const size_t lineEnd = raw.find("\r\n");
	if (lineEnd == std::string::npos) {
		sendResponse(clientFd, 400, "Bad Request", "{\"error\":\"bad_request\"}");
		return;
	}

	const std::string requestLine = raw.substr(0, lineEnd);
	const size_t methodEnd = requestLine.find(' ');
	const size_t pathEnd = requestLine.find(' ', methodEnd + 1);
	if (methodEnd == std::string::npos || pathEnd == std::string::npos) {
		sendResponse(clientFd, 400, "Bad Request", "{\"error\":\"bad_request\"}");
		return;
	}

	const std::string method = requestLine.substr(0, methodEnd);
	std::string path = requestLine.substr(methodEnd + 1, pathEnd - methodEnd - 1);
	const size_t query = path.find('?');
	if (query != std::string::npos) {
		path = path.substr(0, query);
	}

	int contentLength = 0;
	bool hasContentLength = false;
	bool chunked = false;
	std::string token;

	size_t cursor = lineEnd + 2;
	while (cursor < headerEnd) {
		const size_t next = raw.find("\r\n", cursor);
		if (next == std::string::npos || next > headerEnd) {
			break;
		}
		const char *line = raw.c_str() + cursor;
		const size_t lineLen = next - cursor;
		const char *colon = static_cast<const char *>(memchr(line, ':', lineLen));
		if (colon != NULL) {
			const size_t nameLen = static_cast<size_t>(colon - line);
			const std::string value = trimCopy(colon + 1, line + lineLen);
			if (headerNameEquals(line, nameLen, "content-length")) {
				char *end = NULL;
				const long parsed = strtol(value.c_str(), &end, 10);
				if (end == value.c_str() || *end != '\0' || parsed < 0) {
					sendResponse(clientFd, 400, "Bad Request", "{\"error\":\"bad_request\"}");
					return;
				}
				contentLength = static_cast<int>(parsed);
				hasContentLength = true;
			} else if (headerNameEquals(line, nameLen, "transfer-encoding")) {
				if (value.find("chunked") != std::string::npos) {
					chunked = true;
				}
			} else if (headerNameEquals(line, nameLen, "x-nightpager-token")) {
				token = value;
			}
		}
		cursor = next + 2;
	}

	if (chunked) {
		sendResponse(clientFd, 400, "Bad Request", "{\"error\":\"bad_request\"}");
		return;
	}

	std::string body = raw.substr(headerEnd + 4);
	if (hasContentLength) {
		if (contentLength > kMaxBodyBytes) {
			sendResponse(clientFd, 413, "Payload Too Large", "{\"error\":\"too_large\"}");
			return;
		}
		if (recvExact(clientFd, body, static_cast<size_t>(contentLength)) != 0) {
			return;
		}
		if (body.size() > static_cast<size_t>(contentLength)) {
			body.resize(static_cast<size_t>(contentLength));
		}
	} else if (!body.empty() && method == "POST") {
		sendResponse(clientFd, 400, "Bad Request", "{\"error\":\"bad_request\"}");
		return;
	}

	if (path == "/health") {
		if (method != "GET") {
			sendResponse(clientFd, 405, "Method Not Allowed", "{\"error\":\"method\"}");
			return;
		}
		sendResponse(clientFd, 200, "OK", "{\"status\":\"ok\"}");
		return;
	}

	if (path == "/api/alert") {
		if (method != "POST") {
			sendResponse(clientFd, 405, "Method Not Allowed", "{\"error\":\"method\"}");
			return;
		}
		if (token != kHttpToken) {
			LOGI_TRACE("NightPager HTTP unauthorized");
			sendResponse(clientFd, 401, "Unauthorized", "{\"error\":\"unauthorized\"}");
			return;
		}

		AlertPayload payload;
		if (!parseAlertJson(body, payload)) {
			sendResponse(clientFd, 400, "Bad Request", "{\"error\":\"bad_json\"}");
			return;
		}
		if (!AppEventQueue::getInstance().tryPush(payload)) {
			LOGI_TRACE("NightPager HTTP queue full");
			sendResponse(clientFd, 503, "Service Unavailable", "{\"error\":\"queue_full\"}");
			return;
		}
		LOGI_TRACE("NightPager HTTP alert accepted");
		sendResponse(clientFd, 202, "Accepted", "{\"accepted\":true}");
		return;
	}

	sendResponse(clientFd, 404, "Not Found", "{\"error\":\"not_found\"}");
}
