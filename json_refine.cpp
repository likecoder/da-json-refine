#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <map>
#include <stack>
#include <cctype>
#include <algorithm>
#include <stdexcept>

// ANSI 颜色转义序列
#define COLOR_RESET "\033[0m"
#define COLOR_KEY "\033[1;34m"    // 蓝色高亮键名
#define COLOR_STRING "\033[1;32m" // 绿色高亮字符串
#define COLOR_NUMBER "\033[1;33m" // 黄色高亮数字
#define COLOR_BOOL "\033[1;35m"   // 洋红色高亮布尔值
#define COLOR_NULL "\033[1;31m"   // 红色高亮null

// 配置选项
struct Config {
    bool use_tabs = false;          // 是否使用制表符缩进
    size_t indent_width = 4;        // 缩进宽度
    bool sort_keys = false;         // 是否排序对象键
    bool enable_color = true;       // 是否启用颜色高亮
    bool compress = false;          // 是否启用压缩模式
};

// JSON 节点类型
enum class NodeType {
    OBJECT,
    ARRAY,
    STRING,
    NUMBER,
    BOOLEAN,
    NULL_VALUE
};

// JSON 节点基类
struct JsonNode {
    virtual ~JsonNode() = default;
    virtual NodeType get_type() const = 0;
    virtual void serialize(std::ostream& os, const Config& config, size_t indent_level = 0) const = 0;
    virtual void validate(size_t& line, size_t& col) const = 0;
};

// JSON 对象节点
struct JsonObject : public JsonNode {
    std::map<std::string, JsonNode*> members;

    NodeType get_type() const override { return NodeType::OBJECT; }

    void serialize(std::ostream& os, const Config& config, size_t indent_level) const override {
        if (members.empty()) {
            os << "{}";
            return;
        }

        if (!config.compress) {
            os << "{\n";
            std::string indent = get_indent(config, indent_level + 1);
            std::string next_indent = get_indent(config, indent_level);
            size_t i = 0;

            for (const auto& pair : members) {
                os << indent;
                print_string(os, pair.first, config);
                os << ": ";
                pair.second->serialize(os, config, indent_level + 1);
                if (i != members.size() - 1) {
                    os << ",";
                }
                os << "\n";
                i++;
            }
            os << next_indent << "}";
        } else {
            os << "{";
            size_t i = 0;
            for (const auto& pair : members) {
                print_string(os, pair.first, config);
                os << ":";
                pair.second->serialize(os, config, 0);
                if (i != members.size() - 1) {
                    os << ",";
                }
                i++;
            }
            os << "}";
        }
    }

    void validate(size_t& line, size_t& col) const override {
        for (const auto& pair : members) {
            col += pair.first.size() + 2;
            pair.second->validate(line, col);
        }
    }

private:
    static std::string get_indent(const Config& config, size_t level) {
        std::string indent;
        if (config.use_tabs) {
            indent.append(level, '\t');
        } else {
            indent.append(level * config.indent_width, ' ');
        }
        return indent;
    }

    static void print_string(std::ostream& os, const std::string& str, const Config& config) {
        if (config.enable_color) {
            os << COLOR_KEY << "\"" << str << "\"" << COLOR_RESET;
        } else {
            os << "\"" << str << "\"";
        }
    }
};

// JSON 数组节点
struct JsonArray : public JsonNode {
    std::vector<JsonNode*> elements;

    NodeType get_type() const override { return NodeType::ARRAY; }

    void serialize(std::ostream& os, const Config& config, size_t indent_level) const override {
        if (elements.empty()) {
            os << "[]";
            return;
        }

        if (!config.compress) {
            os << "[\n";
            std::string indent = get_indent(config, indent_level + 1);
            std::string next_indent = get_indent(config, indent_level);
            size_t i = 0;

            for (const auto& elem : elements) {
                os << indent;
                elem->serialize(os, config, indent_level + 1);
                if (i != elements.size() - 1) {
                    os << ",";
                }
                os << "\n";
                i++;
            }
            os << next_indent << "]";
        } else {
            os << "[";
            size_t i = 0;
            for (const auto& elem : elements) {
                elem->serialize(os, config, 0);
                if (i != elements.size() - 1) {
                    os << ",";
                }
                i++;
            }
            os << "]";
        }
    }

    void validate(size_t& line, size_t& col) const override {
        for (const auto& elem : elements) {
            elem->validate(line, col);
            col++;
        }
    }

private:
    static std::string get_indent(const Config& config, size_t level) {
        std::string indent;
        if (config.use_tabs) {
            indent.append(level, '\t');
        } else {
            indent.append(level * config.indent_width, ' ');
        }
        return indent;
    }
};

// JSON 字符串节点
struct JsonString : public JsonNode {
    std::string value;

    NodeType get_type() const override { return NodeType::STRING; }

    void serialize(std::ostream& os, const Config& config, size_t) const override {
        if (config.enable_color) {
            os << COLOR_STRING << "\"" << escape_string(value) << "\"" << COLOR_RESET;
        } else {
            os << "\"" << escape_string(value) << "\"";
        }
    }

    void validate(size_t&, size_t& col) const override {
        col += value.size() + 2;
    }

private:
    static std::string escape_string(const std::string& str) {
        std::string result;
        for (char c : str) {
            switch (c) {
                case '"': result += "\\\""; break;
                case '\\': result += "\\\\"; break;
                case '/': result += "/"; break;
                case '\b': result += "\\b"; break;
                case '\f': result += "\\f"; break;
                case '\n': result += "\\n"; break;
                case '\r': result += "\\r"; break;
                case '\t': result += "\\t"; break;
                default:
                    if (std::iscntrl(static_cast<unsigned char>(c))) {
                        result += "\\u";
                        char buf[5];
                        std::snprintf(buf, sizeof(buf), "%04x", static_cast<unsigned char>(c));
                        result += buf;
                    } else {
                        result += c;
                    }
                    break;
            }
        }
        return result;
    }
};

// JSON 数值节点
struct JsonNumber : public JsonNode {
    std::string value;

    NodeType get_type() const override { return NodeType::NUMBER; }

    void serialize(std::ostream& os, const Config& config, size_t) const override {
        if (config.enable_color) {
            os << COLOR_NUMBER << value << COLOR_RESET;
        } else {
            os << value;
        }
    }

    void validate(size_t&, size_t& col) const override {
        col += value.size();
    }
};

// JSON 布尔节点
struct JsonBoolean : public JsonNode {
    bool value;

    JsonBoolean(bool v) : value(v) {}

    NodeType get_type() const override { return NodeType::BOOLEAN; }

    void serialize(std::ostream& os, const Config& config, size_t) const override {
        if (config.enable_color) {
            os << COLOR_BOOL << (value ? "true" : "false") << COLOR_RESET;
        } else {
            os << (value ? "true" : "false");
        }
    }

    void validate(size_t&, size_t& col) const override {
        col += value ? 4 : 5;
    }
};

// JSON Null 节点
struct JsonNull : public JsonNode {
    NodeType get_type() const override { return NodeType::NULL_VALUE; }

    void serialize(std::ostream& os, const Config& config, size_t) const override {
        if (config.enable_color) {
            os << COLOR_NULL << "null" << COLOR_RESET;
        } else {
            os << "null";
        }
    }

    void validate(size_t&, size_t& col) const override {
        col += 4;
    }
};

// JSON 解析器
class JsonParser {
public:
    JsonParser(const std::string& input, const Config& config) : input_(input), pos_(0), line_(1), col_(1), config_(config) {}

    JsonNode* parse() {
        skip_whitespace();
        JsonNode* node = parse_value();
        skip_whitespace();
        if (pos_ < input_.size()) {
            syntax_error("Unexpected trailing characters");
        }
        return node;
    }

    ~JsonParser() {
        // 这里省略了节点内存释放，实际项目中需要实现递归销毁
    }

private:
    const std::string& input_;
    size_t pos_;
    size_t line_;
    size_t col_;
    const Config& config_;
    std::stack<char> bracket_stack_;

    void skip_whitespace() {
        while (pos_ < input_.size() && std::isspace(static_cast<unsigned char>(input_[pos_]))) {
            if (input_[pos_] == '\n') {
                line_++;
                col_ = 1;
            } else {
                col_++;
            }
            pos_++;
        }
    }

    char peek() const {
        return pos_ < input_.size() ? input_[pos_] : '\0';
    }

    char consume() {
        char c = input_[pos_];
        pos_++;
        col_++;
        return c;
    }

    void match(char expected) {
        skip_whitespace();
        if (peek() != expected) {
            syntax_error(std::string("Expected '").append(1, expected).append("'"));
        }
        consume();
    }

    void syntax_error(const std::string& message) {
        throw std::runtime_error(std::string("Syntax error at line ") + std::to_string(line_) + ", column " + std::to_string(col_) + ": " + message);
    }

    JsonNode* parse_value() {
        skip_whitespace();
        char c = peek();

        if (c == '{') {
            bracket_stack_.push('{');
            return parse_object();
        } else if (c == '[') {
            bracket_stack_.push('[');
            return parse_array();
        } else if (c == '"') {
            return parse_string();
        } else if (c == 't' || c == 'f') {
            return parse_boolean();
        } else if (c == 'n') {
            return parse_null();
        } else if (std::isdigit(static_cast<unsigned char>(c)) || c == '-') {
            return parse_number();
        } else {
            syntax_error(std::string("Unexpected character '").append(1, c).append("'"));
            return nullptr;
        }
    }

    JsonNode* parse_object() {
        JsonObject* obj = new JsonObject();
        consume(); // 消耗 '{'

        skip_whitespace();
        if (peek() == '}') {
            consume();
            if (!bracket_stack_.empty() && bracket_stack_.top() == '{') {
                bracket_stack_.pop();
            }
            return obj;
        }

        while (true) {
            skip_whitespace();
            std::string key = parse_string_literal();
            match(':');
            JsonNode* value = parse_value();
            obj->members[key] = value;

            skip_whitespace();
            if (peek() == '}') {
                consume();
                if (!bracket_stack_.empty() && bracket_stack_.top() == '{') {
                    bracket_stack_.pop();
                }
                break;
            } else if (peek() == ',') {
                consume();
            } else {
                syntax_error("Expected ',' or '}'");
            }
        }

        // 如果启用了键排序，则重新排序成员
        if (config_.sort_keys) {
            std::map<std::string, JsonNode*> sorted_members(obj->members.begin(), obj->members.end());
            obj->members.swap(sorted_members);
        }

        return obj;
    }

    JsonNode* parse_array() {
        JsonArray* arr = new JsonArray();
        consume(); // 消耗 '['

        skip_whitespace();
        if (peek() == ']') {
            consume();
            if (!bracket_stack_.empty() && bracket_stack_.top() == '[') {
                bracket_stack_.pop();
            }
            return arr;
        }

        while (true) {
            JsonNode* value = parse_value();
            arr->elements.push_back(value);

            skip_whitespace();
            if (peek() == ']') {
                consume();
                if (!bracket_stack_.empty() && bracket_stack_.top() == '[') {
                    bracket_stack_.pop();
                }
                break;
            } else if (peek() == ',') {
                consume();
            } else {
                syntax_error("Expected ',' or ']'");
            }
        }

        return arr;
    }

    std::string parse_string_literal() {
        match('"');
        std::string result;

        while (pos_ < input_.size() && input_[pos_] != '"') {
            char c = input_[pos_];
            if (c == '\\') {
                pos_++;
                col_++;
                if (pos_ >= input_.size()) {
                    syntax_error("Unterminated escape sequence");
                }
                c = input_[pos_];
                switch (c) {
                    case '"': result += '"'; break;
                    case '\\': result += '\\'; break;
                    case '/': result += '/'; break;
                    case 'b': result += '\b'; break;
                    case 'f': result += '\f'; break;
                    case 'n': result += '\n'; break;
                    case 'r': result += '\r'; break;
                    case 't': result += '\t'; break;
                    case 'u': {
                        // 解析 Unicode 转义
                        if (pos_ + 4 >= input_.size()) {
                            syntax_error("Incomplete Unicode escape sequence");
                        }
                        std::string hex = input_.substr(pos_ + 1, 4);
                        // 简单的 Unicode 处理，实际项目中可以完善
                        result += '?'; // 占位符
                        pos_ += 4;
                        col_ += 4;
                        break;
                    }
                    default:
                        syntax_error(std::string("Invalid escape character '").append(1, c).append("'"));
                        break;
                }
            } else if (std::iscntrl(static_cast<unsigned char>(c))) {
                syntax_error(std::string("Control character in string: 0x") + std::to_string(static_cast<unsigned char>(c)));
            } else {
                result += c;
            }
            pos_++;
            col_++;
        }

        match('"');
        return result;
    }

    JsonNode* parse_string() {
        JsonString* str = new JsonString();
        str->value = parse_string_literal();
        return str;
    }

    JsonNode* parse_boolean() {
        if (input_.substr(pos_, 4) == "true") {
            pos_ += 4;
            col_ += 4;
            return new JsonBoolean{true};
        } else if (input_.substr(pos_, 5) == "false") {
            pos_ += 5;
            col_ +=5;
            return new JsonBoolean{false};
        } else {
            syntax_error("Invalid boolean value");
            return nullptr;
        }
    }

    JsonNode* parse_null() {
        if (input_.substr(pos_, 4) == "null") {
            pos_ +=4;
            col_ +=4;
            return new JsonNull();
        } else {
            syntax_error("Expected 'null'");
            return nullptr;
        }
    }

    JsonNode* parse_number() {
        size_t start = pos_;

        if (peek() == '-') {
            consume();
        }

        if (peek() == '0') {
            consume();
            if (std::isdigit(static_cast<unsigned char>(peek()))) {
                syntax_error("Leading zero not allowed in numbers");
            }
        } else if (std::isdigit(static_cast<unsigned char>(peek()))) {
            while (std::isdigit(static_cast<unsigned char>(peek()))) {
                consume();
            }
        } else {
            syntax_error("Invalid number format");
        }

        if (peek() == '.') {
            consume();
            if (!std::isdigit(static_cast<unsigned char>(peek()))) {
                syntax_error("Expected digit after decimal point");
            }
            while (std::isdigit(static_cast<unsigned char>(peek()))) {
                consume();
            }
        }

        if (peek() == 'e' || peek() == 'E') {
            consume();
            if (peek() == '+' || peek() == '-') {
                consume();
            }
            if (!std::isdigit(static_cast<unsigned char>(peek()))) {
                syntax_error("Expected digit in exponent");
            }
            while (std::isdigit(static_cast<unsigned char>(peek()))) {
                consume();
            }
        }

        JsonNumber* num = new JsonNumber();
        num->value = input_.substr(start, pos_ - start);
        return num;
    }
};

void print_usage() {
    std::cout << "JSON Refine - A C++ JSON formatter and validator\n";
    std::cout << "Usage: json_refine [options] [input_file]\n";
    std::cout << "Options:\n";
    std::cout << "  -h, --help                Show this help message\n";
    std::cout << "  -t, --tabs                Use tabs instead of spaces for indentation\n";
    std::cout << "  -w, --width <n>           Set indent width (default: 4)\n";
    std::cout << "  -s, --sort-keys           Sort object keys alphabetically\n";
    std::cout << "  -c, --compress            Compress JSON output (remove all whitespace)\n";
    std::cout << "  --color                   Force enable color highlighting even in compress mode\n";
    std::cout << "  --no-color                Disable color highlighting\n";
    std::cout << "  -o, --output <file>       Write output to file instead of stdout\n";
}

int main(int argc, char* argv[]) {
    Config config;
    std::string input_file;
    std::string output_file;

    // 解析命令行参数
    for (int i = 1; i < argc; i++) {
        std::string arg = argv[i];
        if (!arg.empty() && arg[0] == '-') {
            if (arg == "-h" || arg == "--help") {
                print_usage();
                return 0;
            } else if (arg == "-t" || arg == "--tabs") {
                config.use_tabs = true;
            } else if (arg == "-w" || arg == "--width") {
                if (i + 1 >= argc) {
                    std::cerr << "Error: Missing argument for --width\n";
                    return 1;
                }
                config.indent_width = std::stoul(argv[++i]);
            } else if (arg == "-s" || arg == "--sort-keys") {
                config.sort_keys = true;
            } else if (arg == "-c" || arg == "--compress") {
                config.compress = true;
                // 不再自动禁用颜色，让用户自己选择
            } else if (arg == "--no-color") {
                config.enable_color = false;
            } else if (arg == "--color") {
                config.enable_color = true;
            } else if (arg == "-o" || arg == "--output") {
                if (i + 1 >= argc) {
                    std::cerr << "Error: Missing argument for --output\n";
                    return 1;
                }
                output_file = argv[++i];
            } else {
                std::cerr << "Error: Unknown option " << arg << "\n";
                print_usage();
                return 1;
            }
        } else {
            if (input_file.empty()) {
                input_file = arg;
            } else {
                std::cerr << "Error: Unexpected argument " << arg << "\n";
                print_usage();
                return 1;
            }
        }
    }

    // 读取输入
    std::string input;
    if (input_file.empty()) {
        // 从标准输入读取
        std::string line;
        while (std::getline(std::cin, line)) {
            input += line + "\n";
        }
    } else {
        std::ifstream file(input_file);
        if (!file.is_open()) {
            std::cerr << "Error: Could not open input file " << input_file << "\n";
            return 1;
        }
        input = std::string((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    }

    try {
        // 解析 JSON
        JsonParser parser(input, config);
        JsonNode* root = parser.parse();

        // 输出结果
        if (output_file.empty()) {
            root->serialize(std::cout, config);
            std::cout << std::endl;
        } else {
            std::ofstream file(output_file);
            if (!file.is_open()) {
                std::cerr << "Error: Could not open output file " << output_file << "\n";
                return 1;
            }
            root->serialize(file, config);
            file << std::endl;
        }

        // 释放内存（简化实现）
        delete root;
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}
