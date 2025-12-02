// json-formatter.h
// JSON格式化工具的头文件
#ifndef JSON_FORMATTER_H
#define JSON_FORMATTER_H

#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <stack>
#include <map>
#include <algorithm>
#include <cctype>
#include <stdexcept>
#include <memory>
#include <sstream>
#include <iomanip>

// ANSI escape codes for terminal colors
namespace Color {
    const std::string RESET = "\033[0m";
    const std::string RED = "\033[31m";
    const std::string GREEN = "\033[32m";
    const std::string YELLOW = "\033[33m";
    const std::string BLUE = "\033[34m";
    const std::string MAGENTA = "\033[35m";
    const std::string CYAN = "\033[36m";
    const std::string WHITE = "\033[37m";
    const std::string GRAY = "\033[90m";
}

// Token types for JSON parser
enum TokenType {
    T_EOF,
    T_OBJECT_START,   // { 
    T_OBJECT_END,     // }
    T_ARRAY_START,    // [
    T_ARRAY_END,      // ]
    T_COLON,          // :
    T_COMMA,          // ,
    T_STRING,         // "..."
    T_NUMBER,         // -123.45e6
    T_TRUE,           // true
    T_FALSE,          // false
    T_NULL            // null
};

// Token structure
struct Token {
    TokenType type;
    std::string value;
    int line;
    int column;
    
    Token(TokenType t = T_EOF, const std::string& v = "", int l = 0, int c = 0)
        : type(t), value(v), line(l), column(c) {}
};

// Lexer (tokenizer) class
class Lexer {
public:
    Lexer(const std::string& input)
        : input_(input), position_(0), line_(1), column_(1) {}
    
    Token nextToken();
    
private:
    std::string input_;
    size_t position_;
    int line_;
    int column_;
    
    bool isAtEnd() const;
    char peek(int offset = 0) const;
    void advance();
    void skipWhitespace();
    Token readString();
    Token readNumber();
    Token readKeyword();
};

// JSON value type enumeration
enum JSONType {
    JSON_OBJECT,
    JSON_ARRAY,
    JSON_STRING,
    JSON_NUMBER,
    JSON_BOOL,
    JSON_NULL
};

// Forward declarations
class JSONValue;
class JSONString;
class JSONNumber;
class JSONBool;
class JSONNull;
class JSONArray;
class JSONObject;

// Base JSON value class
class JSONValue {
public:
    virtual ~JSONValue() = default;
    virtual JSONType type() const = 0;
    virtual void prettyPrint(std::ostream& os, int indent = 0, bool useTabs = false, int tabSize = 2,
                            bool color = false, bool sortKeys = false) const = 0;
    virtual void compactPrint(std::ostream& os) const = 0;
    virtual std::string toString(bool pretty = false, int indent = 0, bool useTabs = false,
                                 int tabSize = 2, bool color = false, bool sortKeys = false) const = 0;
};

// JSON string value
class JSONString : public JSONValue {
public:
    JSONString(const std::string& value);
    
    JSONType type() const override;
    
    const std::string& value() const;
    
    void prettyPrint(std::ostream& os, int indent, bool useTabs, int tabSize,
                    bool color, bool sortKeys) const override;
    
    void compactPrint(std::ostream& os) const override;
    
    std::string toString(bool pretty = false, int indent = 0, bool useTabs = false,
                         int tabSize = 2, bool color = false, bool sortKeys = false) const override;
    
private:
    std::string value_;
};

// JSON number value
class JSONNumber : public JSONValue {
public:
    JSONNumber(const std::string& value);
    
    JSONType type() const override;
    
    const std::string& value() const;
    
    void prettyPrint(std::ostream& os, int indent, bool useTabs, int tabSize,
                    bool color, bool sortKeys) const override;
    
    void compactPrint(std::ostream& os) const override;
    
    std::string toString(bool pretty = false, int indent = 0, bool useTabs = false,
                         int tabSize = 2, bool color = false, bool sortKeys = false) const override;
    
private:
    std::string value_;
};

// JSON boolean value
class JSONBool : public JSONValue {
public:
    JSONBool(bool value);
    
    JSONType type() const override;
    
    bool value() const;
    
    void prettyPrint(std::ostream& os, int indent, bool useTabs, int tabSize,
                    bool color, bool sortKeys) const override;
    
    void compactPrint(std::ostream& os) const override;
    
    std::string toString(bool pretty = false, int indent = 0, bool useTabs = false,
                         int tabSize = 2, bool color = false, bool sortKeys = false) const override;
    
private:
    bool value_;
};

// JSON null value
class JSONNull : public JSONValue {
public:
    JSONType type() const override;
    
    void prettyPrint(std::ostream& os, int indent, bool useTabs, int tabSize,
                    bool color, bool sortKeys) const override;
    
    void compactPrint(std::ostream& os) const override;
    
    std::string toString(bool pretty = false, int indent = 0, bool useTabs = false,
                         int tabSize = 2, bool color = false, bool sortKeys = false) const override;
};

// JSON array
class JSONArray : public JSONValue {
public:
    JSONArray();
    
    JSONType type() const override;
    
    const std::vector<std::unique_ptr<JSONValue>>& elements() const;
    
    void addElement(std::unique_ptr<JSONValue> element);
    
    size_t size() const;
    
    void prettyPrint(std::ostream& os, int indent = 0, bool useTabs = false, int tabSize = 2,
                    bool color = false, bool sortKeys = false) const override;
    
    void compactPrint(std::ostream& os) const override;
    
    std::string toString(bool pretty = false, int indent = 0, bool useTabs = false,
                         int tabSize = 2, bool color = false, bool sortKeys = false) const override;
    
private:
    std::vector<std::unique_ptr<JSONValue>> elements_;
    
    void printIndent(std::ostream& os, int indent, bool useTabs, int tabSize) const;
};

// JSON object
class JSONObject : public JSONValue {
public:
    JSONObject();
    
    JSONType type() const override;
    
    const std::map<std::string, std::unique_ptr<JSONValue>>& properties() const;
    
    void addProperty(const std::string& key, std::unique_ptr<JSONValue> value);
    
    size_t size() const;
    
    void prettyPrint(std::ostream& os, int indent = 0, bool useTabs = false, int tabSize = 2,
                    bool color = false, bool sortKeys = false) const override;
    
    void compactPrint(std::ostream& os) const override;
    
    std::string toString(bool pretty = false, int indent = 0, bool useTabs = false,
                         int tabSize = 2, bool color = false, bool sortKeys = false) const override;
    
private:
    std::map<std::string, std::unique_ptr<JSONValue>> properties_;
    
    void printIndent(std::ostream& os, int indent, bool useTabs, int tabSize) const;
};

// JSON parser
class JSONParser {
public:
    JSONParser(Lexer& lexer);
    
    std::unique_ptr<JSONValue> parse();
    
private:
    Lexer& lexer_;
    Token currentToken_;
    
    void expect(TokenType expectedType);
    void consume();
    std::string tokenTypeName(TokenType type);
    std::unique_ptr<JSONValue> parseValue();
    std::unique_ptr<JSONValue> parseObject();
    std::unique_ptr<JSONValue> parseArray();
    std::unique_ptr<JSONValue> parseString();
    std::unique_ptr<JSONValue> parseNumber();
    std::unique_ptr<JSONValue> parseTrue();
    std::unique_ptr<JSONValue> parseFalse();
    std::unique_ptr<JSONValue> parseNull();
};

// Main JSON formatter class
class JSONFormatter {
public:
    struct Options {
        bool pretty;
        int indentWidth;
        bool useTabs;
        bool compress;
        bool checkSyntax;
        bool color;
        bool sortKeys;
        
        Options();
        Options(bool p, int i, bool t, bool c, bool ch, bool co, bool s);
    };
    
    JSONFormatter(const Options& opts = Options());
    
    std::string format(const std::string& jsonInput);
    
    // Validate JSON syntax only
    static bool validate(const std::string& jsonInput, std::string& errorMessage);
    
private:
    Options options_;
};

#endif // JSON_FORMATTER_H