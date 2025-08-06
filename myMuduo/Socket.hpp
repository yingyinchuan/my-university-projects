#pragma once

#include "Common.hpp"

#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

class Socket
{
public:
	Socket() : sockfd_(-1) {}
	Socket(int fd) : sockfd_(fd) {}
	~Socket() { Close(); }

	int Sockfd() const
	{
		return sockfd_;
	}

	bool CreateServer(uint16_t port, const string& ip = "0.0.0.0")
	{
		if (!Create())
			return false;

		if (!Bind(ip, port))
			return false;

		if (!Listen())
			return false;

		cout << "Server created and listening on port " << port << "\n";
		ReuseAddress();
		return true;
	}

	bool CreateClient(uint16_t port, const string& ip)
	{
		if (!Create())
			return false;
		if (!Connect(ip, port))
			return false;
		return true;
	}

	void Close()
	{
		if (sockfd_ != -1)
		{
			close(sockfd_);
			sockfd_ = -1;
		}
	}

	int Accept()
	{
		struct sockaddr_in client;
		socklen_t len = sizeof(client);
		int newfd = accept(sockfd_, (struct sockaddr*)&client, &len);
		if (newfd < 0)
		{
			perror("accept failed");
			cout << "sockfd_: " << sockfd_ << ", errno: " << errno << endl;
			return -1;
		}

		return newfd;
	}

	void ReuseAddress()
	{
		int opt1 = 1;
		setsockopt(sockfd_, SOL_SOCKET, SO_REUSEADDR, (void*)&opt1, sizeof(int));
		int opt2 = 1;
		setsockopt(sockfd_, SOL_SOCKET, SO_REUSEPORT, (void*)&opt2, sizeof(int));
	}

	void NonBlock()
	{
		int flag = fcntl(sockfd_, F_GETFL, 0);
		fcntl(sockfd_, F_SETFL, flag | O_NONBLOCK);
	}

	ssize_t NonBlockRecv(void* buf, size_t len)
	{
		return Recv(buf, len, MSG_DONTWAIT);
	}

	ssize_t NonBlockSend(const void* buf, size_t len)
	{
		return Send(buf, len, MSG_DONTWAIT);
	}

private:
	int sockfd_;

	bool Create()
	{
		sockfd_ = socket(AF_INET, SOCK_STREAM, 0);
		if (sockfd_ < 0)
		{
			perror("create failed");
			return false;
		}
		return true;
	}

	bool Bind(const std::string& ip, uint16_t port)
	{
		struct sockaddr_in addr;
		addr.sin_family = AF_INET;
		addr.sin_port = htons(port);
		if (inet_pton(AF_INET, ip.c_str(), &addr.sin_addr) <= 0)
		{
			perror("Invalid IP address format");
			return false;
		}

		if (::bind(sockfd_, (struct sockaddr*)&addr, sizeof(addr)) < 0)
		{
			perror("bind failed");
			return false;
		}
		return true;
	}

	bool Listen(int backLog = 1024)
	{
		int ret = listen(sockfd_, backLog);
		if (ret < 0)
		{
			perror("listen failed");
			return false;
		}
		return true;
	}

	bool Connect(const string& ip, uint16_t port)
	{
		struct sockaddr_in addr;
		addr.sin_family = AF_INET;
		addr.sin_port = htons(port);
		addr.sin_addr.s_addr = inet_addr(ip.c_str());
		socklen_t len = sizeof(struct sockaddr_in);

		if (::connect(sockfd_, (struct sockaddr*)&addr, len) < 0)
		{
			perror("connect failed");
			return false;
		}
		return true;
	}

public:
	ssize_t Recv(void* buf, size_t len, int flag = 0)
	{
		ssize_t ret = recv(sockfd_, buf, len, flag);
		if (ret <= 0)
		{
			if (errno == EAGAIN || errno == EINTR)
				return 0;
			perror("recv failed");
			return -1;
		}
		return ret;
	}

	ssize_t Send(const void* buf, size_t len, int flag = 0)
	{
		ssize_t ret = send(sockfd_, buf, len, flag);
		if (ret <= 0)
		{
			if (errno == EAGAIN || errno == EINTR)
				return 0;
			perror("send failed");
			return -1;
		}
		return ret;
	}
};