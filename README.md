# json-refine - JSON格式化与校验工具

一个功能强大的JSON格式化与校验工具，支持美化排版、压缩处理、语法校验、终端语法高亮等功能。

## 功能特性

### 1. 智能缩进与格式化
- 根据大括号和中括号的嵌套层级自动调整缩进深度
- 支持自定义缩进风格：空格或制表符
- 可配置缩进宽度（默认为4个空格）

### 2. JSON数据压缩
- 移除源码中所有无意义的空白字符、换行符以及制表符
- 将多行结构化的JSON文本转换为紧凑的单行字符串
- 显著减少JSON数据的存储空间

### 3. 严格的语法校验
- 利用栈结构检测括号匹配情况
- 检查键值对格式及特殊字符的合法性
- 准确输出错误发生的行号与列号
- 支持仅校验语法而不进行格式化

### 4. 终端语法高亮
- 利用ANSI转义序列为不同类型的JSON元素分配颜色
- 区分显示对象键名、字符串值、数值、布尔值及空值
- 提升JSON数据的阅读体验
- 可通过选项禁用颜色

### 5. 对象键名排序
- 提供选项在格式化输出时按照字母顺序重新排列对象内部的键值对
- 便于用户对比两个JSON文件之间的差异

### 6. 稳健的字符流解析
- 正确处理字符串内部的转义字符与Unicode编码
- 确保在解析包含复杂内容的字符串时不会误判为结构结束标记
- 支持从文件或标准输入读取JSON数据

## 技术实现

- **开发语言**：C++11
- **解析算法**：递归下降分析
- **数据结构**：面向对象设计，使用类层次结构表示不同类型的JSON值
- **依赖关系**：不依赖第三方大型库，仅使用C++标准库

## 安装方法

### 使用Makefile安装（推荐）

1. 克隆或下载项目源码到本地
2. 进入项目根目录
3. 执行以下命令编译项目：
   ```bash
   make
   ```
4. 执行以下命令安装程序：
   ```bash
   sudo make install
   ```

### 手动编译安装

1. 克隆或下载项目源码到本地
2. 进入项目根目录
3. 执行以下命令编译源文件：
   ```bash
   g++ -std=c++11 -Wall -Wextra -O2 json_parser.cpp json_formatter.cpp main.cpp -o json-refine
   ```
4. 将生成的可执行文件复制到系统PATH目录中：
   ```bash
   sudo cp json-refine /usr/local/bin/
   sudo chmod 755 /usr/local/bin/json-refine
   ```

## 使用方法

### 命令行选项

```
json-refine v1.0.0
JSON格式化与校验工具

用法: json-refine [选项] [输入文件]

选项:
  -h, --help                显示此帮助信息
  -v, --version             显示程序版本信息
  -c, --compress            压缩JSON数据（移除所有空白字符）
  -s, --sort-keys           对对象键名进行排序
  -i, --indent <width>      设置缩进宽度（默认为4）
  -t, --tabs                 使用制表符而不是空格进行缩进
  -n, --no-color             禁用终端语法高亮
  -o, --output <file>       将结果输出到指定文件
  -V, --validate             仅校验JSON语法，不进行格式化
```

### 使用示例

1. **基本格式化**：
   ```bash
   json-refine input.json
   ```

2. **自定义缩进**：
   ```bash
   json-refine --indent 2 --sort-keys input.json
   ```

3. **使用制表符缩进**：
   ```bash
   json-refine --tabs input.json
   ```

4. **压缩JSON**：
   ```bash
   json-refine --compress input.json -o output.min.json
   ```

5. **仅校验语法**：
   ```bash
   json-refine --validate input.json
   ```

6. **从标准输入读取**：
   ```bash
   cat input.json | json-refine
   ```

7. **禁用语法高亮**：
   ```bash
   json-refine --no-color input.json
   ```

## 项目结构

```
json-refine/
├── json_parser.h      # JSON解析器头文件
├── json_parser.cpp    # JSON解析器实现文件
├── json_formatter.h   # JSON格式化器头文件
├── json_formatter.cpp # JSON格式化器实现文件
├── main.cpp            # 主程序文件
├── Makefile            # 编译脚本
└── README.md           # 项目文档
```

## 数据类型支持

- **对象（Object）**：键值对的集合
- **数组（Array）**：有序的值列表
- **字符串（String）**：Unicode字符序列
- **数值（Number）**：整数或浮点数
- **布尔值（Boolean）**：true或false
- **空值（Null）**：null

## 错误处理

工具会对以下类型的错误进行检测和报告：

- 语法错误（如缺少逗号、括号不匹配等）
- 无效的JSON值
- 字符串中的控制字符
- 无效的转义序列
- 无效的Unicode编码
- 意外的文件结束

## 卸载方法

使用以下命令卸载程序：

```bash
sudo make uninstall
```

或者手动删除可执行文件：

```bash
sudo rm -f /usr/local/bin/json-refine
```

## 许可证

本项目采用MIT许可证，详情请参考LICENSE文件。

## 贡献

欢迎提交Issue和Pull Request来改进这个项目。

## 联系方式

如有问题或建议，请通过以下方式联系：

- 提交Issue：https://github.com/yourusername/json-refine/issues
- 发送邮件：your.email@example.com
