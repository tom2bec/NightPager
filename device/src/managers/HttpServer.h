#ifndef MANAGERS_HTTPSERVER_H_
#define MANAGERS_HTTPSERVER_H_

#include <pthread.h>

class HttpServer {
public:
	static const int kHttpPort = 8080;

	static HttpServer& getInstance();

	void start();
	void stop();

private:
	HttpServer();
	~HttpServer();
	HttpServer(const HttpServer&);
	HttpServer& operator=(const HttpServer&);

	static void *threadMain(void *self);
	void run();
	void closeListen();
	void handleClient(int clientFd);
	void wakeThread();

	pthread_t mThread;
	int mListenFd;
	int mWakeReadFd;
	int mWakeWriteFd;
	bool mStarted;
	bool mStop;
};

#endif
