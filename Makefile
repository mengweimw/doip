CC=gcc
CFLAGS=-Wall -O2 -pthread
BUILD_DIR=build

# 源文件和头文件
CLIENT_SRCS=main_client.c doip_client.c
SERVER_SRCS=main_server.c doip_server.c

CLIENT_OBJS=$(patsubst %.c,$(BUILD_DIR)/%.o,$(CLIENT_SRCS))
SERVER_OBJS=$(patsubst %.c,$(BUILD_DIR)/%.o,$(SERVER_SRCS))

all: $(BUILD_DIR) $(BUILD_DIR)/doip_client $(BUILD_DIR)/doip_server

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

# 生成 doip_client
$(BUILD_DIR)/doip_client: $(CLIENT_OBJS)
	$(CC) $(CFLAGS) -o $@ $(CLIENT_OBJS)

# 生成 doip_server
$(BUILD_DIR)/doip_server: $(SERVER_OBJS)
	$(CC) $(CFLAGS) -o $@ $(SERVER_OBJS)

# 通用规则：将所有 .o 文件放到 build 目录
$(BUILD_DIR)/%.o: %.c doip_client.h doip_server.h doip_common.h
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -rf $(BUILD_DIR)

.PHONY: all clean