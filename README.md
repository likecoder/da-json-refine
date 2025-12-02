# JSON Refine - C++ JSON 格式化与校验工具

一个轻量级、不依赖第三方大型库的C++ JSON处理工具，提供格式化、压缩、校验、语法高亮等功能。

## 功能特性

### 1. 智能格式化引擎
- 自动根据括号嵌套层级调整缩进深度
- 支持自定义缩进风格：空格或制表符
- 可配置缩进宽度（默认4个空格）

### 2. 数据压缩
- 移除所有无意义空白字符、换行符、制表符
- 将多行JSON转换为紧凑单行格式，减少存储空间占用

### 3. 严格语法校验
- 使用递归下降解析器实现完整的JSON语法检查
- 栈结构检测括号匹配
- 准确报告错误位置（行号和列号）
- 验证键值对格式和特殊字符合法性

### 4. 终端语法高亮
- 使用ANSI转义序列为不同JSON元素着色
  - 键名：蓝色高亮
  - 字符串值：绿色高亮
  - 数值：黄色高亮
  - 布尔值：洋红色高亮
  - Null值：红色高亮

### 5. 键名排序
- 支持按字母顺序重新排列对象键值对
- 便于对比两个JSON文件之间的差异

### 6. 稳健的字符流解析
- 正确处理字符串内部的转义字符
- 支持Unicode编码解析
- 防止误判结构结束标记

## 编译方法

### 使用CMake编译

1. 创建构建目录：
```bash
mkdir build
cd build
```

2. 运行CMake配置：
```bash
cmake ..
```

3. 编译项目：
```bash
cmake --build .
```

4. （可选）安装到系统：
```bash
cmake --install .
```

### 直接使用g++编译

```bash
g++ -std=c++17 -Wall -Wextra -o json_refine json_refine.cpp
```

## 使用方法

### 基本用法

```bash
# 格式化JSON文件并输出到终端
./json_refine input.json

# 格式化JSON文件并保存到输出文件
./json_refine input.json -o output.json

# 从标准输入读取JSON并格式化
cat input.json | ./json_refine
```

### 命令行选项

| 选项 | 说明 |
|------|------|
| `-h, --help` | 显示帮助信息 |
| `-t, --tabs` | 使用制表符代替空格缩进 |
| `-w, --width <n>` | 设置缩进宽度（默认4） |
| `-s, --sort-keys` | 按字母顺序排序对象键 |
| `-c, --compress` | 压缩JSON输出，移除所有空白字符 |
| `--color` | 强制启用颜色高亮，即使在压缩模式下 |
| `--no-color` | 禁用终端颜色高亮 |
| `-o, --output <file>` | 将结果写入指定文件 |

### 使用示例

#### 格式化JSON文件
```bash
./json_refine -w 2 input.json -o formatted.json
```

#### 压缩JSON文件
```bash
./json_refine -c input.json -o compressed.json
```

#### 排序JSON键名
```bash
./json_refine -s input.json -o sorted.json
```

#### 使用制表符缩进
```bash
./json_refine -t input.json
```

#### 禁用颜色输出
```bash
./json_refine --no-color input.json > output.json
```

## 错误处理

当JSON存在语法错误时，工具会输出详细的错误信息，包含错误位置和描述：

```
Error: Syntax error at line 3, column 10: Expected ',' or '}'
```

## 技术实现

### 解析器
- 采用递归下降解析器实现JSON语法解析
- 基于字符流的逐字符处理
- 完整实现JSON RFC 8259规范

### 数据结构
- 使用多态节点结构存储JSON抽象语法树
- 支持所有JSON类型：对象、数组、字符串、数字、布尔值、Null

### 内存管理
- 示例实现中简化了内存管理，生产环境中建议完善递归销毁逻辑

## 系统要求

- C++17 或更高版本的编译器
- CMake 3.10+（可选）
- 支持ANSI颜色的终端（Windows Terminal、xterm、iTerm2等）

## 许可证

MIT License
