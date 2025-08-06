PROTOC = protoc
PROTOS = test.proto
CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -g -O2
LDFLAGS = -lbrpc -lprotobuf -lgflags -lleveldb -lssl -lcrypto -lpthread -ldl -lfmt -letcd-cpp-api

all: registry discovery

# 生成 protobuf 文件
test.pb.cc test.pb.h: $(PROTOS)
	$(PROTOC) --cpp_out=. $<

registry: registry.cc test.pb.cc
	$(CXX) $(CXXFLAGS) $^ -o $@ $(LDFLAGS)

discovery: discovery.cc test.pb.cc
	$(CXX) $(CXXFLAGS) $^ -o $@ $(LDFLAGS)

clean:
	rm -f registry discovery *.o test
.pb.*
