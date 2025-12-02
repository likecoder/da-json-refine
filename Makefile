# Makefile for json-refine

# 编译器和编译选项
CXX = g++
CXXFLAGS = -std=c++11 -Wall -Wextra -O2
LDFLAGS = 

# 目标文件和可执行文件
TARGET = json-refine
OBJS = json_parser.o json_formatter.o main.o

# 头文件依赖
DEPS = json_parser.h json_formatter.h

# 默认目标
all: $(TARGET)

# 链接目标文件生成可执行文件
$(TARGET): $(OBJS)
	$(CXX) $(OBJS) -o $(TARGET) $(LDFLAGS)

# 编译源文件生成目标文件
%.o: %.cpp $(DEPS)
	$(CXX) $(CXXFLAGS) -c $< -o $@

# 清理生成的文件
clean:
	rm -f $(OBJS) $(TARGET)

# 安装程序
install:
	# 创建安装目录
	mkdir -p /usr/local/bin
	# 复制可执行文件
	cp $(TARGET) /usr/local/bin/
	# 设置执行权限
	chmod 755 /usr/local/bin/$(TARGET)
	# 显示安装完成信息
	echo "json-refine 已成功安装到 /usr/local/bin/"

# 卸载程序
uninstall:
	# 删除可执行文件
	rm -f /usr/local/bin/$(TARGET)
	# 显示卸载完成信息
	echo "json-refine 已成功卸载"

# 伪目标
.PHONY: all clean install uninstall
