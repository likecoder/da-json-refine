#ifndef JSON_FORMATTER_H
#define JSON_FORMATTER_H

#include "json_parser.h"
#include <string>
#include <iostream>

// 格式化配置选项
struct FormatConfig {
    // 缩进风格：true使用空格，false使用制表符
    bool useSpaces = true;
    
    // 缩进宽度（当useSpaces为true时有效）
    int indentWidth = 4;
    
    // 是否压缩JSON（移除所有空白字符）
    bool compress = false;
    
    // 是否对对象键名进行排序
    bool sortKeys = false;
    
    // 是否启用终端语法高亮
    bool enableHighlighting = true;
};

// JSON格式化器类
class JsonFormatter {
public:
    JsonFormatter() = default;
    ~JsonFormatter() = default;
    
    // 设置格式化配置
    void setConfig(const FormatConfig& config);
    
    // 获取当前格式化配置
    const FormatConfig& getConfig() const;
    
    // 格式化JSON值为字符串
    std::string format(const JsonValue* value) const;
    
    // 格式化JSON值并输出到流
    void format(const JsonValue* value, std::ostream& os) const;
    
    // 压缩JSON字符串
    std::string compress(const std::string& json) const;
    
    // 美化JSON字符串
    std::string beautify(const std::string& json, const FormatConfig& config = FormatConfig()) const;
    
    // 应用语法高亮
    std::string applyHighlighting(const std::string& json) const;
    
    // 检查是否支持ANSI颜色
    bool isAnsiSupported() const;
    
private:
    // 格式化配置
    FormatConfig config;
    
    // 递归格式化JSON值
    void formatValue(const JsonValue* value, std::ostream& os, int indentLevel) const;
    
    // 格式化对象
    void formatObject(const JsonObject* obj, std::ostream& os, int indentLevel) const;
    
    // 格式化数组
    void formatArray(const JsonArray* arr, std::ostream& os, int indentLevel) const;
    
    // 格式化字符串
    void formatString(const JsonString* str, std::ostream& os) const;
    
    // 格式化数值
    void formatNumber(const JsonNumber* num, std::ostream& os) const;
    
    // 格式化布尔值
    void formatBoolean(const JsonBoolean* boolean, std::ostream& os) const;
    
    // 格式化空值
    void formatNull(const JsonNull* null, std::ostream& os) const;
    
    // 输出缩进
    void outputIndent(std::ostream& os, int indentLevel) const;
    
    // 输出换行符（如果不是压缩模式）
    void outputNewline(std::ostream& os) const;
    
    // 输出逗号和换行符（如果不是压缩模式）
    void outputCommaNewline(std::ostream& os, int indentLevel) const;
};

// ANSI颜色代码枚举
enum class AnsiColor {
    RESET = 0,
    BLACK = 30,
    RED = 31,
    GREEN = 32,
    YELLOW = 33,
    BLUE = 34,
    MAGENTA = 35,
    CYAN = 36,
    WHITE = 37,
    
    // 亮色
    BRIGHT_BLACK = 90,
    BRIGHT_RED = 91,
    BRIGHT_GREEN = 92,
    BRIGHT_YELLOW = 93,
    BRIGHT_BLUE = 94,
    BRIGHT_MAGENTA = 95,
    BRIGHT_CYAN = 96,
    BRIGHT_WHITE = 97
};

// ANSI颜色工具函数
std::string ansiColor(AnsiColor color);
std::string ansiBold();
std::string ansiReset();

#endif // JSON_FORMATTER_H
