// json-formatter.cpp
// A C++ JSON formatter and validator without external dependencies
// Features:
// - Recursive descent parsing
// - Pretty formatting with customizable indentation
// - Compression (minification)
// - Strict syntax validation with error reporting
// - Terminal syntax highlighting
// - Key sorting
// - Proper escape character handling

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
    
    Token nextToken() {
        skipWhitespace();
        
        if (isAtEnd()) {
            return Token(T_EOF, "", line_, column_);
        }
        
        char c = peek();
        
        // Object/Array start/end
        if (c == '{') {
            advance();
            return Token(T_OBJECT_START, "{", line_, column_ - 1);
        }
        if (c == '}') {
            advance();
            return Token(T_OBJECT_END, "}", line_, column_ - 1);
        }
        if (c == '[') {
            advance();
            return Token(T_ARRAY_START, "[", line_, column_ - 1);
        }
        if (c == ']') {
            advance();
            return Token(T_ARRAY_END, "]", line_, column_ - 1);
        }
        
        // Punctuation
        if (c == ':') {
            advance();
            return Token(T_COLON, ":", line_, column_ - 1);
        }
        if (c == ',') {
            advance();
            return Token(T_COMMA, ",", line_, column_ - 1);
        }
        
        // Strings
        if (c == '"') {
            return readString();
        }
        
        // Numbers
        if (isdigit(c) || (c == '-' && isdigit(peek(1)))) {
            return readNumber();
        }
        
        // Keywords (true, false, null)
        if (isalpha(c)) {
            return readKeyword();
        }
        
        // Unexpected character
        throw std::runtime_error(
            "Unexpected character '" + std::string(1, c) + 
            "' at line " + std::to_string(line_) + 
            ", column " + std::to_string(column_));
    }
    
private:
    std::string input_;
    size_t position_;
    int line_;
    int column_;
    
    bool isAtEnd() const {
        return position_ >= input_.size();
    }
    
    char peek(int offset = 0) const {
        if (position_ + offset >= input_.size()) {
            return '\0';
        }
        return input_[position_ + offset];
    }
    
    void advance() {
        if (peek() == '\n') {
            line_++;
            column_ = 1;
        } else {
            column_++;
        }
        position_++;
    }
    
    void skipWhitespace() {
        while (!isAtEnd() && isspace(peek())) {
            advance();
        }
    }
    
    Token readString() {
        advance(); // Skip opening quote
        std::string str;
        int startLine = line_;
        int startColumn = column_;
        
        while (!isAtEnd() && peek() != '"') {
            if (peek() == '\n') {
                throw std::runtime_error(
                    "Unterminated string at line " + std::to_string(startLine) + 
                    ", column " + std::to_string(startColumn));
            }
            
            // Handle escape sequences
            if (peek() == '\\') {
                advance();
                if (isAtEnd()) {
                    throw std::runtime_error(
                        "Invalid escape sequence at line " + std::to_string(line_) + 
                        ", column " + std::to_string(column_));
                }
                char escape = peek();
                switch (escape) {
                    case '"': str += '"'; break;
                    case '\\': str += '\\'; break;
                    case '/': str += '/'; break;
                    case 'b': str += '\b'; break;
                    case 'f': str += '\f'; break;
                    case 'n': str += '\n'; break;
                    case 'r': str += '\r'; break;
                    case 't': str += '\t'; break;
                    case 'u': 
                        // Handle Unicode escape sequences (\uXXXX)
                        if (isAtEnd() || !isxdigit(peek(1)) || !isxdigit(peek(2)) ||
                            !isxdigit(peek(3)) || !isxdigit(peek(4))) {
                            throw std::runtime_error(
                                "Invalid Unicode escape sequence at line " + 
                                std::to_string(line_) + 
                                ", column " + std::to_string(column_));
                        }
                        // For simplicity, we'll just keep the \uXXXX format
                        str += "\\u";
                        str += peek(1);
                        str += peek(2);
                        str += peek(3);
                        str += peek(4);
                        advance(); // Skip 'u'
                        advance();
                        advance();
                        advance();
                        break;
                    default:
                        // Invalid escape character
                        throw std::runtime_error(
                            "Invalid escape character '" + std::string(1, escape) + 
                            "' at line " + std::to_string(line_) + 
                            ", column " + std::to_string(column_));
                }
            } else {
                str += peek();
            }
            advance();
        }
        
        if (isAtEnd()) {
            throw std::runtime_error(
                "Unterminated string at line " + std::to_string(startLine) + 
                ", column " + std::to_string(startColumn));
        }
        
        advance(); // Skip closing quote
        return Token(T_STRING, str, startLine, startColumn);
    }
    
    Token readNumber() {
        std::string num;
        int startLine = line_;
        int startColumn = column_;
        
        // Handle optional minus
        if (peek() == '-') {
            num += '-';
            advance();
        }
        
        // Integer part
        if (!isdigit(peek())) {
            throw std::runtime_error(
                "Invalid number format at line " + std::to_string(startLine) + 
                ", column " + std::to_string(startColumn));
        }
        while (isdigit(peek())) {
            num += peek();
            advance();
        }
        
        // Decimal part
        if (peek() == '.') {
            num += '.';
            advance();
            if (!isdigit(peek())) {
                throw std::runtime_error(
                    "Invalid decimal number format at line " + 
                    std::to_string(line_) + 
                    ", column " + std::to_string(column_));
            }
            while (isdigit(peek())) {
                num += peek();
                advance();
            }
        }
        
        // Exponent part
        if (peek() == 'e' || peek() == 'E') {
            num += peek();
            advance();
            if (peek() == '+' || peek() == '-') {
                num += peek();
                advance();
            }
            if (!isdigit(peek())) {
                throw std::runtime_error(
                    "Invalid exponent format at line " + std::to_string(line_) + 
                    ", column " + std::to_string(column_));
            }
            while (isdigit(peek())) {
                num += peek();
                advance();
            }
        }
        
        return Token(T_NUMBER, num, startLine, startColumn);
    }
    
    Token readKeyword() {
        std::string keyword;
        int startLine = line_;
        int startColumn = column_;
        
        while (!isAtEnd() && isalpha(peek())) {
            keyword += peek();
            advance();
        }
        
        if (keyword == "true") {
            return Token(T_TRUE, "true", startLine, startColumn);
        } else if (keyword == "false") {
            return Token(T_FALSE, "false", startLine, startColumn);
        } else if (keyword == "null") {
            return Token(T_NULL, "null", startLine, startColumn);
        } else {
            throw std::runtime_error(
                "Unknown keyword '" + keyword + 
                "' at line " + std::to_string(startLine) + 
                ", column " + std::to_string(startColumn));
        }
    }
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
    JSONString(const std::string& value) : value_(value) {}
    
    JSONType type() const override { return JSON_STRING; }
    
    const std::string& value() const { return value_; }
    
    void prettyPrint(std::ostream& os, int indent, bool useTabs, int tabSize,
                    bool color, bool sortKeys) const override {
        if (color) {
            os << Color::GREEN;
        }
        // Escape characters for output
        os << '"';
        for (char c : value_) {
            switch (c) {
                case '"': os << '\\' << '"'; break;
                case '\\': os << '\\' << '\\'; break;
                case '/': os << '\\' << '/'; break;
                case '\b': os << "\\b"; break;
                case '\f': os << "\\f"; break;
                case '\n': os << "\\n"; break;
                case '\r': os << "\\r"; break;
                case '\t': os << "\\t"; break;
                default:
                    if (c >= 0 && c < 32) {
                        // Handle control characters
                        os << "\\u" << std::hex << std::uppercase << std::setw(4) << std::setfill('0') << (int)c;
                    } else {
                        os << c;
                    }
            }
        }
        os << '"';
        if (color) {
            os << Color::RESET;
        }
    }
    
    void compactPrint(std::ostream& os) const override {
        prettyPrint(os, 0, false, 2, false, false);
    }
    
    std::string toString(bool pretty = false, int indent = 0, bool useTabs = false,
                         int tabSize = 2, bool color = false, bool sortKeys = false) const override {
        std::ostringstream oss;
        prettyPrint(oss, indent, useTabs, tabSize, color, sortKeys);
        return oss.str();
    }
    
private:
    std::string value_;
};

// JSON number value
class JSONNumber : public JSONValue {
public:
    JSONNumber(const std::string& value) : value_(value) {}
    
    JSONType type() const override { return JSON_NUMBER; }
    
    const std::string& value() const { return value_; }
    
    void prettyPrint(std::ostream& os, int indent, bool useTabs, int tabSize,
                    bool color, bool sortKeys) const override {
        if (color) {
            os << Color::YELLOW;
        }
        os << value_;
        if (color) {
            os << Color::RESET;
        }
    }
    
    void compactPrint(std::ostream& os) const override {
        os << value_;
    }
    
    std::string toString(bool pretty = false, int indent = 0, bool useTabs = false,
                         int tabSize = 2, bool color = false, bool sortKeys = false) const override {
        std::ostringstream oss;
        prettyPrint(oss, indent, useTabs, tabSize, color, sortKeys);
        return oss.str();
    }
    
private:
    std::string value_;
};

// JSON boolean value
class JSONBool : public JSONValue {
public:
    JSONBool(bool value) : value_(value) {}
    
    JSONType type() const override { return JSON_BOOL; }
    
    bool value() const { return value_; }
    
    void prettyPrint(std::ostream& os, int indent, bool useTabs, int tabSize,
                    bool color, bool sortKeys) const override {
        if (color) {
            os << Color::BLUE;
        }
        os << (value_ ? "true" : "false");
        if (color) {
            os << Color::RESET;
        }
    }
    
    void compactPrint(std::ostream& os) const override {
        os << (value_ ? "true" : "false");
    }
    
    std::string toString(bool pretty = false, int indent = 0, bool useTabs = false,
                         int tabSize = 2, bool color = false, bool sortKeys = false) const override {
        std::ostringstream oss;
        prettyPrint(oss, indent, useTabs, tabSize, color, sortKeys);
        return oss.str();
    }
    
private:
    bool value_;
};

// JSON null value
class JSONNull : public JSONValue {
public:
    JSONType type() const override { return JSON_NULL; }
    
    void prettyPrint(std::ostream& os, int indent, bool useTabs, int tabSize,
                    bool color, bool sortKeys) const override {
        if (color) {
            os << Color::MAGENTA;
        }
        os << "null";
        if (color) {
            os << Color::RESET;
        }
    }
    
    void compactPrint(std::ostream& os) const override {
        os << "null";
    }
    
    std::string toString(bool pretty = false, int indent = 0, bool useTabs = false,
                         int tabSize = 2, bool color = false, bool sortKeys = false) const override {
        std::ostringstream oss;
        prettyPrint(oss, indent, useTabs, tabSize, color, sortKeys);
        return oss.str();
    }
};

// Forward declarations
class JSONArray;
class JSONObject;

// JSON array
class JSONArray : public JSONValue {
public:
    JSONArray() = default;
    
    JSONType type() const override { return JSON_ARRAY; }
    
    const std::vector<std::unique_ptr<JSONValue>>& elements() const { return elements_; }
    
    void addElement(std::unique_ptr<JSONValue> element) {
        elements_.push_back(std::move(element));
    }
    
    size_t size() const { return elements_.size(); }
    
    void prettyPrint(std::ostream& os, int indent = 0, bool useTabs = false, int tabSize = 2,
                    bool color = false, bool sortKeys = false) const override {
        os << "[";
        
        if (!elements_.empty()) {
            int newIndent = indent + 1;
            for (size_t i = 0; i < elements_.size(); ++i) {
                os << '\n';
                printIndent(os, newIndent, useTabs, tabSize);
                elements_[i]->prettyPrint(os, newIndent, useTabs, tabSize, color, sortKeys);
                
                if (i != elements_.size() - 1) {
                    os << ',';
                }
            }
            os << '\n';
            printIndent(os, indent, useTabs, tabSize);
        }
        
        os << "]";
    }
    
    void compactPrint(std::ostream& os) const override {
        os << "[";
        for (size_t i = 0; i < elements_.size(); ++i) {
            elements_[i]->compactPrint(os);
            if (i != elements_.size() - 1) {
                os << ',';
            }
        }
        os << "]";
    }
    
    std::string toString(bool pretty = false, int indent = 0, bool useTabs = false,
                         int tabSize = 2, bool color = false, bool sortKeys = false) const override {
        std::ostringstream oss;
        prettyPrint(oss, indent, useTabs, tabSize, color, sortKeys);
        return oss.str();
    }
    
private:
    std::vector<std::unique_ptr<JSONValue>> elements_;
    
    void printIndent(std::ostream& os, int indent, bool useTabs, int tabSize) const {
        if (useTabs) {
            for (int i = 0; i < indent; ++i) {
                os << '\t';
            }
        } else {
            for (int i = 0; i < indent * tabSize; ++i) {
                os << ' ';
            }
        }
    }
};

// JSON object
class JSONObject : public JSONValue {
public:
    JSONObject() = default;
    
    JSONType type() const override { return JSON_OBJECT; }
    
    const std::map<std::string, std::unique_ptr<JSONValue>>& properties() const { return properties_; }
    
    void addProperty(const std::string& key, std::unique_ptr<JSONValue> value) {
        properties_[key] = std::move(value);
    }
    
    size_t size() const { return properties_.size(); }
    
    void prettyPrint(std::ostream& os, int indent = 0, bool useTabs = false, int tabSize = 2,
                    bool color = false, bool sortKeys = false) const override {
        os << "{";
        
        if (!properties_.empty()) {
            int newIndent = indent + 1;
            
            // Create sorted copy if sortKeys is true
            std::vector<std::pair<std::string, const JSONValue*>> sortedProps;
            for (const auto& pair : properties_) {
                sortedProps.emplace_back(pair.first, pair.second.get());
            }
            
            if (sortKeys) {
                std::sort(sortedProps.begin(), sortedProps.end(),
                         [](const auto& a, const auto& b) {
                             return a.first < b.first;
                         });
            }
            
            for (size_t i = 0; i < sortedProps.size(); ++i) {
                const auto& pair = sortedProps[i];
                os << '\n';
                printIndent(os, newIndent, useTabs, tabSize);
                
                // Print key
                if (color) {
                    os << Color::CYAN;
                }
                // Escape key for output
                os << '"';
                for (char c : pair.first) {
                    switch (c) {
                        case '"': os << '\\' << '"'; break;
                        case '\\': os << '\\' << '\\'; break;
                        default: os << c;
                    }
                }
                os << '"';
                if (color) {
                    os << Color::RESET;
                }
                
                os << ": ";
                pair.second->prettyPrint(os, newIndent, useTabs, tabSize, color, sortKeys);
                
                if (i != sortedProps.size() - 1) {
                    os << ',';
                }
            }
            os << '\n';
            printIndent(os, indent, useTabs, tabSize);
        }
        
        os << "}";
    }
    
    void compactPrint(std::ostream& os) const override {
        os << "{";
        size_t count = 0;
        for (const auto& pair : properties_) {
            // Print key
            os << '"';
            for (char c : pair.first) {
                switch (c) {
                    case '"': os << '\\' << '"'; break;
                    case '\\': os << '\\' << '\\'; break;
                    default: os << c;
                }
            }
            os << '"';
            
            os << ':';
            pair.second->compactPrint(os);
            
            if (++count != properties_.size()) {
                os << ',';
            }
        }
        os << "}";
    }
    
    std::string toString(bool pretty = false, int indent = 0, bool useTabs = false,
                         int tabSize = 2, bool color = false, bool sortKeys = false) const override {
        std::ostringstream oss;
        prettyPrint(oss, indent, useTabs, tabSize, color, sortKeys);
        return oss.str();
    }
    
private:
    std::map<std::string, std::unique_ptr<JSONValue>> properties_;
    
    void printIndent(std::ostream& os, int indent, bool useTabs, int tabSize) const {
        if (useTabs) {
            for (int i = 0; i < indent; ++i) {
                os << '\t';
            }
        } else {
            for (int i = 0; i < indent * tabSize; ++i) {
                os << ' ';
            }
        }
    }
};

// JSON parser
class JSONParser {
public:
    JSONParser(Lexer& lexer) : lexer_(lexer), currentToken_(lexer.nextToken()) {}
    
    std::unique_ptr<JSONValue> parse() {
        return parseValue();
    }
    
private:
    Lexer& lexer_;
    Token currentToken_;
    
    void expect(TokenType expectedType) {
        if (currentToken_.type != expectedType) {
            throw std::runtime_error(
                "Expected " + tokenTypeName(expectedType) + 
                " but got " + tokenTypeName(currentToken_.type) +
                " at line " + std::to_string(currentToken_.line) + 
                ", column " + std::to_string(currentToken_.column));
        }
        currentToken_ = lexer_.nextToken();
    }
    
    void consume() {
        currentToken_ = lexer_.nextToken();
    }
    
    std::string tokenTypeName(TokenType type) {
        switch (type) {
            case T_EOF: return "EOF";
            case T_OBJECT_START: return "{";
            case T_OBJECT_END: return "}";
            case T_ARRAY_START: return "[";
            case T_ARRAY_END: return "]";
            case T_COLON: return ":";
            case T_COMMA: return ",";
            case T_STRING: return "string";
            case T_NUMBER: return "number";
            case T_TRUE: return "true";
            case T_FALSE: return "false";
            case T_NULL: return "null";
            default: return "unknown token";
        }
    }
    
    std::unique_ptr<JSONValue> parseValue() {
        switch (currentToken_.type) {
            case T_OBJECT_START:
                return parseObject();
            case T_ARRAY_START:
                return parseArray();
            case T_STRING:
                return parseString();
            case T_NUMBER:
                return parseNumber();
            case T_TRUE:
                return parseTrue();
            case T_FALSE:
                return parseFalse();
            case T_NULL:
                return parseNull();
            default:
                throw std::runtime_error(
                    "Unexpected token " + tokenTypeName(currentToken_.type) +
                    " at line " + std::to_string(currentToken_.line) + 
                    ", column " + std::to_string(currentToken_.column));
        }
    }
    
    std::unique_ptr<JSONValue> parseObject() {
        expect(T_OBJECT_START);
        auto obj = std::make_unique<JSONObject>();
        
        if (currentToken_.type != T_OBJECT_END) {
            while (true) {
                // Parse key
                expect(T_STRING);
                std::string key = currentToken_.value;
                consume();
                
                // Parse colon
                expect(T_COLON);
                
                // Parse value
                std::unique_ptr<JSONValue> value = parseValue();
                
                // Add to object
                obj->addProperty(key, std::move(value));
                
                // Check for comma or end of object
                if (currentToken_.type == T_COMMA) {
                    consume();
                } else {
                    break;
                }
            }
        }
        
        expect(T_OBJECT_END);
        return obj;
    }
    
    std::unique_ptr<JSONValue> parseArray() {
        expect(T_ARRAY_START);
        auto arr = std::make_unique<JSONArray>();
        
        if (currentToken_.type != T_ARRAY_END) {
            while (true) {
                std::unique_ptr<JSONValue> value = parseValue();
                arr->addElement(std::move(value));
                
                if (currentToken_.type == T_COMMA) {
                    consume();
                } else {
                    break;
                }
            }
        }
        
        expect(T_ARRAY_END);
        return arr;
    }
    
    std::unique_ptr<JSONValue> parseString() {
        std::string value = currentToken_.value;
        expect(T_STRING);
        return std::make_unique<JSONString>(value);
    }
    
    std::unique_ptr<JSONValue> parseNumber() {
        std::string value = currentToken_.value;
        expect(T_NUMBER);
        return std::make_unique<JSONNumber>(value);
    }
    
    std::unique_ptr<JSONValue> parseTrue() {
        expect(T_TRUE);
        return std::make_unique<JSONBool>(true);
    }
    
    std::unique_ptr<JSONValue> parseFalse() {
        expect(T_FALSE);
        return std::make_unique<JSONBool>(false);
    }
    
    std::unique_ptr<JSONValue> parseNull() {
        expect(T_NULL);
        return std::make_unique<JSONNull>();
    }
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
        
        Options() : pretty(true), indentWidth(2), useTabs(false), 
                     compress(false), checkSyntax(true), color(true), sortKeys(false) {}
        Options(bool p, int i, bool t, bool c, bool ch, bool co, bool s) 
            : pretty(p), indentWidth(i), useTabs(t), compress(c), 
              checkSyntax(ch), color(co), sortKeys(s) {}
    };
    
    JSONFormatter(const Options& opts = Options()) : options_(opts) {}
    
    std::string format(const std::string& jsonInput) {
        try {
            // Parse the JSON
            Lexer lexer(jsonInput);
            JSONParser parser(lexer);
            std::unique_ptr<JSONValue> root = parser.parse();
            
            // Verify end of input
            Token finalToken = lexer.nextToken();
            if (finalToken.type != T_EOF) {
                throw std::runtime_error(
                    "Unexpected token after JSON data at line " + 
                    std::to_string(finalToken.line) + 
                    ", column " + std::to_string(finalToken.column));
            }
            
            // Format according to options
            std::ostringstream oss;
            if (options_.compress) {
                root->compactPrint(oss);
            } else {
                root->prettyPrint(oss, 0, options_.useTabs, options_.indentWidth,
                                options_.color, options_.sortKeys);
            }
            
            return oss.str();
            
        } catch (const std::exception& e) {
            if (options_.checkSyntax) {
                std::cerr << Color::RED << "Syntax error: " << e.what() << Color::RESET << std::endl;
                exit(EXIT_FAILURE);
            }
            throw;
        }
    }
    
    // Validate JSON syntax only
    static bool validate(const std::string& jsonInput, std::string& errorMessage) {
        try {
            Lexer lexer(jsonInput);
            JSONParser parser(lexer);
            std::unique_ptr<JSONValue> root = parser.parse();
            
            Token finalToken = lexer.nextToken();
            if (finalToken.type != T_EOF) {
                errorMessage = "Unexpected token after JSON data at line " + 
                    std::to_string(finalToken.line) + 
                    ", column " + std::to_string(finalToken.column);
                return false;
            }
            
            return true;
        } catch (const std::exception& e) {
            errorMessage = e.what();
            return false;
        }
    }
    
private:
    Options options_;
};

// Helper functions
std::string readFile(const std::string& filename) {
    std::ifstream file(filename, std::ios::in | std::ios::binary);
    if (!file.is_open()) {
        throw std::runtime_error("Could not open file: " + filename);
    }
    
    std::string content;
    content.reserve(1024 * 1024); // Reserve 1MB initially
    char buffer[4096];
    
    while (file.read(buffer, sizeof(buffer))) {
        content.append(buffer, file.gcount());
    }
    content.append(buffer, file.gcount());
    
    file.close();
    return content;
}

void writeFile(const std::string& filename, const std::string& content) {
    std::ofstream file(filename, std::ios::out | std::ios::binary | std::ios::trunc);
    if (!file.is_open()) {
        throw std::runtime_error("Could not open file for writing: " + filename);
    }
    
    file.write(content.c_str(), content.size());
    file.close();
}

// Command line options parsing
struct CmdOptions {
    std::string inputFile;
    std::string outputFile;
    bool pretty = true;
    int indent = 2;
    bool tabs = false;
    bool compress = false;
    bool checkOnly = false;
    bool color = true;
    bool sortKeys = false;
    bool help = false;
    bool version = false;
};

void printHelp() {
    std::cout << "JSON Formatter and Validator v1.0\n";
    std::cout << "Usage: json-formatter [options] <input> [output]\n\n";
    std::cout << "Options:\n";
    std::cout << "  -h, --help          Show this help message\n";
    std::cout << "  -v, --version       Show version information\n";
    std::cout << "  -c, --compress      Compress JSON (minify)\n";
    std::cout << "  -i, --indent N      Set indentation width (default: 2)\n";
    std::cout << "  -t, --tabs          Use tabs instead of spaces for indentation\n";
    std::cout << "  -n, --no-color      Disable terminal colors\n";
    std::cout << "  -s, --sort-keys     Sort object keys alphabetically\n";
    std::cout << "  -C, --check-only    Only check syntax, don't format\n";
    std::cout << "\nExamples:\n";
    std::cout << "  json-formatter input.json -i 4 output.json\n";
    std::cout << "  json-formatter -c input.json minified.json\n";
    std::cout << "  cat input.json | json-formatter -t -s\n";
    std::cout << "  json-formatter -C input.json\n";
}

void printVersion() {
    std::cout << "JSON Formatter and Validator v1.0\n";
    std::cout << "A C++ JSON formatting and validation tool\n";
    std::cout << "Features: Recursive descent parsing, pretty formatting, compression, syntax checking\n";
}

CmdOptions parseCommandLine(int argc, char* argv[]) {
    CmdOptions opts;
    
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        
        if (arg == "-h" || arg == "--help") {
            opts.help = true;
        } else if (arg == "-v" || arg == "--version") {
            opts.version = true;
        } else if (arg == "-c" || arg == "--compress") {
            opts.compress = true;
            opts.pretty = false;
        } else if (arg == "-i" || arg == "--indent") {
            if (++i < argc) {
                opts.indent = std::stoi(argv[i]);
                if (opts.indent < 1) {
                    throw std::runtime_error("Indent must be at least 1");
                }
            } else {
                throw std::runtime_error("--indent requires an argument");
            }
        } else if (arg == "-t" || arg == "--tabs") {
            opts.tabs = true;
        } else if (arg == "-n" || arg == "--no-color") {
            opts.color = false;
        } else if (arg == "-s" || arg == "--sort-keys") {
            opts.sortKeys = true;
        } else if (arg == "-C" || arg == "--check-only") {
            opts.checkOnly = true;
        } else if (opts.inputFile.empty()) {
            opts.inputFile = arg;
        } else if (opts.outputFile.empty()) {
            opts.outputFile = arg;
        } else {
            throw std::runtime_error("Too many arguments: " + arg);
        }
    }
    
    return opts;
}

// Main function
int main(int argc, char* argv[]) {
    try {
        CmdOptions opts = parseCommandLine(argc, argv);
        
        if (opts.help) {
            printHelp();
            return 0;
        }
        
        if (opts.version) {
            printVersion();
            return 0;
        }
        
        // Read input
        std::string jsonContent;
        
        if (opts.inputFile.empty()) {
            // Read from stdin
            std::ostringstream oss;
            char buffer[4096];
            while (std::cin.read(buffer, sizeof(buffer))) {
                oss << buffer;
            }
            jsonContent = oss.str();
        } else {
            // Read from file
            jsonContent = readFile(opts.inputFile);
        }
        
        // Check only mode
        if (opts.checkOnly) {
            std::string error;
            bool valid = JSONFormatter::validate(jsonContent, error);
            if (valid) {
                std::cout << "JSON is valid" << std::endl;
                return 0;
            } else {
                std::cerr << Color::RED << "JSON is invalid: " << error << Color::RESET << std::endl;
                return 1;
            }
        }
        
        // Configure formatter
        JSONFormatter::Options formatterOpts;
        formatterOpts.pretty = !opts.compress;
        formatterOpts.compress = opts.compress;
        formatterOpts.indentWidth = opts.indent;
        formatterOpts.useTabs = opts.tabs;
        formatterOpts.color = opts.color;
        formatterOpts.sortKeys = opts.sortKeys;
        formatterOpts.checkSyntax = true;
        
        JSONFormatter formatter(formatterOpts);
        std::string formatted = formatter.format(jsonContent);
        
        // Write output
        if (opts.outputFile.empty()) {
            // Write to stdout
            std::cout << formatted << std::endl;
        } else {
            // Write to file
            writeFile(opts.outputFile, formatted);
            std::cout << "Formatted JSON written to " << opts.outputFile << std::endl;
        }
        
        return 0;
        
    } catch (const std::exception& e) {
        std::cerr << Color::RED << "Error: " << e.what() << Color::RESET << std::endl;
        std::cerr << "Use -h or --help for usage information" << std::endl;
        return 1;
    }
}