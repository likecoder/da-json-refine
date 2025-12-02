#ifndef JSON_PARSER_H
#define JSON_PARSER_H

#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <stack>
#include <stdexcept>
#include <cstdint>

// JSON数据类型枚举
enum class JsonType {
    OBJECT,
    ARRAY,
    STRING,
    NUMBER,
    BOOLEAN,
    NULL_VALUE
};

// JSON值的基类
class JsonValue {
public:
    virtual ~JsonValue() = default;
    virtual JsonType getType() const = 0;
    virtual std::string toString() const = 0;
};

// JSON对象类
class JsonObject : public JsonValue {
public:
    using ObjectMap = std::map<std::string, JsonValue*>;
    
    JsonObject() = default;
    ~JsonObject() override;
    
    JsonType getType() const override { return JsonType::OBJECT; }
    std::string toString() const override;
    
    void addMember(const std::string& key, JsonValue* value);
    JsonValue* getMember(const std::string& key) const;
    const ObjectMap& getMembers() const { return members; }
    size_t size() const { return members.size(); }
    
private:
    ObjectMap members;
};

// JSON数组类
class JsonArray : public JsonValue {
public:
    using ArrayVector = std::vector<JsonValue*>;
    
    JsonArray() = default;
    ~JsonArray() override;
    
    JsonType getType() const override { return JsonType::ARRAY; }
    std::string toString() const override;
    
    void addElement(JsonValue* value);
    JsonValue* getElement(size_t index) const;
    const ArrayVector& getElements() const { return elements; }
    size_t size() const { return elements.size(); }
    
private:
    ArrayVector elements;
};

// JSON字符串类
class JsonString : public JsonValue {
public:
    JsonString(const std::string& value) : value(value) {}
    
    JsonType getType() const override { return JsonType::STRING; }
    std::string toString() const override;
    
    const std::string& getValue() const { return value; }
    
private:
    std::string value;
};

// JSON数值类
class JsonNumber : public JsonValue {
public:
    JsonNumber(double value) : value(value) {}
    JsonNumber(int64_t value) : integerValue(value), isInteger(true) {}
    
    JsonType getType() const override { return JsonType::NUMBER; }
    std::string toString() const override;
    
    double getDoubleValue() const { return isInteger ? static_cast<double>(integerValue) : value; }
    int64_t getIntegerValue() const { return integerValue; }
    bool isIntegerValue() const { return isInteger; }
    
private:
    double value = 0.0;
    int64_t integerValue = 0;
    bool isInteger = false;
};

// JSON布尔类
class JsonBoolean : public JsonValue {
public:
    JsonBoolean(bool value) : value(value) {}
    
    JsonType getType() const override { return JsonType::BOOLEAN; }
    std::string toString() const override;
    
    bool getValue() const { return value; }
    
private:
    bool value;
};

// JSON空值类
class JsonNull : public JsonValue {
public:
    JsonType getType() const override { return JsonType::NULL_VALUE; }
    std::string toString() const override;
};

// JSON解析器类
class JsonParser {
public:
    // 解析错误异常类
    class ParseError : public std::runtime_error {
    public:
        ParseError(const std::string& message, size_t line, size_t column)
            : std::runtime_error(message), line(line), column(column) {}
            
        size_t getLine() const { return line; }
        size_t getColumn() const { return column; }
        
private:
        size_t line;
        size_t column;
    };
    
    JsonParser() = default;
    ~JsonParser() = default;
    
    // 解析JSON字符串
    JsonValue* parse(const std::string& json);
    
    // 解析JSON输入流
    JsonValue* parse(std::istream& is);
    
    // 释放JSON值的内存
    void freeJsonValue(JsonValue* value);
    
private:
    // 解析上下文
    struct ParseContext {
        std::istream* is;
        char currentChar;
        size_t line;
        size_t column;
        std::stack<char> bracketStack;
        
        ParseContext(std::istream* is) : is(is), line(1), column(0) {
            advance();
        }
        
        // 前进到下一个字符
        void advance();
        
        // 跳过空白字符
        void skipWhitespace();
        
        // 匹配指定字符
        bool match(char c);
        
        // 期望指定字符
        void expect(char c);
        
        // 检查是否到达输入结束
        bool isEof() const { return currentChar == '\0'; }
    };
    
    // 解析值
    JsonValue* parseValue(ParseContext& context);
    
    // 解析对象
    JsonObject* parseObject(ParseContext& context);
    
    // 解析数组
    JsonArray* parseArray(ParseContext& context);
    
    // 解析字符串
    JsonString* parseString(ParseContext& context);
    
    // 解析数值
    JsonNumber* parseNumber(ParseContext& context);
    
    // 解析布尔值
    JsonBoolean* parseBoolean(ParseContext& context);
    
    // 解析空值
    JsonNull* parseNull(ParseContext& context);
    
    // 解析转义字符
    char parseEscapeCharacter(ParseContext& context);
    
    // 解析Unicode字符
    char32_t parseUnicode(ParseContext& context);
    
    // 根节点
    JsonValue* root = nullptr;
};

#endif // JSON_PARSER_H
