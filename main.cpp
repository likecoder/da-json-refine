#include "json_parser.h"
#include "json_formatter.h"
#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <getopt.h>
#include <stdexcept>

// 程序版本信息
const std::string PROGRAM_VERSION = "1.0.0";
const std::string PROGRAM_NAME = "json-refine";

// 打印程序帮助信息
void printHelp() {
    std::cout << PROGRAM_NAME << " v" << PROGRAM_VERSION << std::endl;
    std::cout << "JSON格式化与校验工具" << std::endl;
    std::cout << std::endl;
    std::cout << "用法: " << PROGRAM_NAME << " [选项] [输入文件]" << std::endl;
    std::cout << std::endl;
    std::cout << "选项: " << std::endl;
    std::cout << "  -h, --help                显示此帮助信息" << std::endl;
    std::cout << "  -v, --version             显示程序版本信息" << std::endl;
    std::cout << "  -c, --compress            压缩JSON数据（移除所有空白字符）" << std::endl;
    std::cout << "  -s, --sort-keys           对对象键名进行排序" << std::endl;
    std::cout << "  -i, --indent <width>      设置缩进宽度（默认为4）" << std::endl;
    std::cout << "  -t, --tabs                 使用制表符而不是空格进行缩进" << std::endl;
    std::cout << "  -n, --no-color             禁用终端语法高亮" << std::endl;
    std::cout << "  -H, --highlight            启用终端语法高亮（默认启用）" << std::endl;
    std::cout << "  -o, --output <file>       将结果输出到指定文件" << std::endl;
    std::cout << "  -V, --validate             仅校验JSON语法，不进行格式化" << std::endl;
    std::cout << std::endl;
    std::cout << "示例: " << std::endl;
    std::cout << "  " << PROGRAM_NAME << " input.json" << std::endl;
    std::cout << "  " << PROGRAM_NAME << " --indent 2 --sort-keys input.json" << std::endl;
    std::cout << "  " << PROGRAM_NAME << " --compress input.json -o output.min.json" << std::endl;
    std::cout << "  " << PROGRAM_NAME << " --validate input.json" << std::endl;
}

// 打印程序版本信息
void printVersion() {
    std::cout << PROGRAM_NAME << " v" << PROGRAM_VERSION << std::endl;
    std::cout << "JSON格式化与校验工具" << std::endl;
}

// 读取文件内容
std::string readFile(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        throw std::runtime_error("无法打开文件: " + filename);
    }
    
    std::string content;
    std::string line;
    
    while (std::getline(file, line)) {
        content += line + '\n';
    }
    
    file.close();
    return content;
}

// 写入文件内容
void writeFile(const std::string& filename, const std::string& content) {
    std::ofstream file(filename);
    if (!file.is_open()) {
        throw std::runtime_error("无法创建文件: " + filename);
    }
    
    file << content;
    file.close();
}

// 主程序入口
int main(int argc, char* argv[]) {
    // 命令行选项
    const char* const short_options = "hvcsitnVi:o:";
    const struct option long_options[] = {
        {"help", no_argument, nullptr, 'h'},
        {"version", no_argument, nullptr, 'v'},
        {"compress", no_argument, nullptr, 'c'},
        {"sort-keys", no_argument, nullptr, 's'},
        {"indent", required_argument, nullptr, 'i'},
        {"tabs", no_argument, nullptr, 't'},
        {"no-color", no_argument, nullptr, 'n'},
        {"highlight", no_argument, nullptr, 'H'},
        {"validate", no_argument, nullptr, 'V'},
        {"output", required_argument, nullptr, 'o'},
        {nullptr, 0, nullptr, 0}
    };
    
    // 初始化配置
    FormatConfig config;
    std::string inputFilename;
    std::string outputFilename;
    bool validateOnly = false;
    
    // 解析命令行选项
    int opt = 0;
    int long_index = 0;
    
    while ((opt = getopt_long(argc, argv, short_options, long_options, &long_index)) != -1) {
        switch (opt) {
            case 'h':
                printHelp();
                return 0;
            case 'v':
                printVersion();
                return 0;
            case 'c':
                config.compress = true;
                break;
            case 's':
                config.sortKeys = true;
                break;
            case 'i': {
                // 使用optind变量来获取-i选项的参数
                if (optind >= argc) {
                    std::cerr << "错误: -i选项需要一个参数（缩进宽度）" << std::endl;
                    return 1;
                }
                int indentWidth = std::stoi(argv[optind]);
                if (indentWidth < 1) {
                    std::cerr << "错误: 缩进宽度必须大于0" << std::endl;
                    return 1;
                }
                config.indentWidth = indentWidth;
                optind++;
                break;
            }
            case 't':
                config.useSpaces = false;
                break;
            case 'n':
                config.enableHighlighting = false;
                break;
            case 'H':
                config.enableHighlighting = true;
                break;
            case 'V':
                validateOnly = true;
                break;
            case 'o':
                outputFilename = optarg;
                break;
            case '?':
                // 无效选项，getopt_long已经打印了错误信息
                return 1;
            default:
                // 不应该到达这里
                return 1;
        }
    }
    
    // 获取输入文件名
    if (optind < argc) {
        inputFilename = argv[optind];
    } else {
        // 如果没有输入文件，从标准输入读取
        inputFilename = "-";
    }
    
    try {
        // 读取输入内容
        std::string inputContent;
        
        if (inputFilename == "-") {
            // 从标准输入读取
            std::string line;
            while (std::getline(std::cin, line)) {
                inputContent += line + '\n';
            }
        } else {
            // 从文件读取
            inputContent = readFile(inputFilename);
        }
        
        // 解析JSON
        JsonParser parser;
        JsonValue* jsonValue = parser.parse(inputContent);
        
        if (validateOnly) {
            // 仅校验语法
            std::cout << "JSON语法校验通过" << std::endl;
            parser.freeJsonValue(jsonValue);
            return 0;
        }
        
        // 格式化JSON
        JsonFormatter formatter;
        formatter.setConfig(config);
        std::string outputContent = formatter.format(jsonValue);
        
        // 如果启用语法高亮且不是压缩模式，则应用高亮
        if (config.enableHighlighting && !config.compress && formatter.isAnsiSupported()) {
            outputContent = formatter.applyHighlighting(outputContent);
        }
        
        // 输出结果
        if (outputFilename.empty()) {
            // 输出到标准输出
            std::cout << outputContent;
        } else {
            // 输出到文件
            writeFile(outputFilename, outputContent);
            std::cout << "处理完成，结果已保存到: " << outputFilename << std::endl;
        }
        
        // 释放内存
        parser.freeJsonValue(jsonValue);
        
        return 0;
    } catch (JsonParser::ParseError& e) {
        // JSON解析错误
        std::cerr << "JSON解析错误: " << e.what() << std::endl;
        std::cerr << "位置: 行 " << e.getLine() << ", 列 " << e.getColumn() << std::endl;
        return 1;
    } catch (std::runtime_error& e) {
        // 其他运行时错误
        std::cerr << "错误: " << e.what() << std::endl;
        return 1;
    } catch (std::exception& e) {
        // 其他异常
        std::cerr << "异常: " << e.what() << std::endl;
        return 1;
    }
}
