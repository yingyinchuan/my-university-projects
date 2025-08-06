# 编译器
CXX := g++

# 编译选项
CXXFLAGS := -std=c++17

# 源文件和头文件目录
SRC := .
INCLUDE := .

# 可执行文件名
CLIENT_EXEC := test_client
SERVER_EXEC := test_server

# 源文件
CLIENT_SRC := $(SRC)/test_client.cc
SERVER_SRC := $(SRC)/test_server.cc

# 目标文件
CLIENT_OBJ := $(CLIENT_SRC:.cc=.o)
SERVER_OBJ := $(SERVER_SRC:.cc=.o)

# Muduo 库路径
MUDUO_LIBS := -lmuduo_net -lmuduo_base -lpthread

# 依赖关系
all: $(CLIENT_EXEC) $(SERVER_EXEC)

# 编译 test_client
$(CLIENT_EXEC): $(CLIENT_OBJ)
	$(CXX) $(CXXFLAGS) -o $@ $^ $(MUDUO_LIBS)

# 编译 test_server
$(SERVER_EXEC): $(SERVER_OBJ)
	$(CXX) $(CXXFLAGS) -o $@ $^ $(MUDUO_LIBS)

# 编译源文件为目标文件
%.o: %.cc
	$(CXX) $(CXXFLAGS) -I$(INCLUDE) -c $< -o $@

# 清理编译生成的文件
clean:
	rm -f $(CLIENT_EXEC) $(SERVER_EXEC) $(CLIENT_OBJ) $(SERVER_OBJ)

.PHONY: all clean
