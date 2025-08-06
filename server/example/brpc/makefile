PROTOC = protoc
PROTOS = test.proto
CXX = g++
CXXFLAGS = -std=c++17 -Wall -I.
LDFLAGS = -lprotobuf -lbrpc -lleveldb -lgflags -lssl -lcrypto -lpthread -ldl

all: server client

# 生成 protobuf 文件
test.pb.cc test.pb.h: $(PROTOS)
	$(PROTOC) --cpp_out=. $<

server: server.cc test.pb.cc
	$(CXX) $(CXXFLAGS) $^ -o $@ $(LDFLAGS)

client: client.cc test.pb.cc
	$(CXX) $(CXXFLAGS) $^ -o $@ $(LDFLAGS)

clean:
	rm -f server client *.o test.pb.*