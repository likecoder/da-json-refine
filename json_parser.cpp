#include "json_parser.h"
#include <sstream>
#include <algorithm>
#include <cctype>
#include <cmath>
#include <locale>
#include <codecvt>

// JsonObject类的实现
JsonObject::~JsonObject() {
    for (auto& pair : members) {
        delete pair.second;
    }
}

std::string JsonObject::toString() const {
    std::stringstream ss;
    ss << "{";
    bool first = true;
    for (auto& pair : members) {
        if (!first) {
            ss << ",";
        }
        ss << "\"" << pair.first << "\":" << pair.second->toString();
        first = false;
    }
    ss << "}";
    return ss.str();
}

void JsonObject::addMember(const std::string& key, JsonValue* value) {
    auto it = members.find(key);
    if (it != members.end()) {
        delete it->second;
        it->second = value;
    } else {
        members[key] = value;
    }
}

JsonValue* JsonObject::getMember(const std::string& key) const {
    auto it = members.find(key);
    return it != members.end() ? it->second : nullptr;
}

// JsonArray类的实现
JsonArray::~JsonArray() {
    for (auto& element : elements) {
        delete element;
    }
}

std::string JsonArray::toString() const {
    std::stringstream ss;
    ss << "[";
    bool first = true;
    for (auto& element : elements) {
        if (!first) {
            ss << ",";
        }
        ss << element->toString();
        first = false;
    }
    ss << "]";
    return ss.str();
}

void JsonArray::addElement(JsonValue* value) {
    elements.push_back(value);
}

JsonValue* JsonArray::getElement(size_t index) const {
    if (index >= elements.size()) {
        return nullptr;
    }
    return elements[index];
}

// JsonString类的实现
std::string JsonString::toString() const {
    std::stringstream ss;
    ss << "\"";
    for (char c : value) {
        switch (c) {
            case '\\': ss << "\\\\";
            case '\"': ss << "\\\"";
            case '\b': ss << "\\b";
            case '\f': ss << "\\f";
            case '\n': ss << "\\n";
            case '\r': ss << "\\r";
            case '\t': ss << "\\t";
            default: ss << c;
        }
    }
    ss << "\"";
    return ss.str();
}

// JsonNumber类的实现
std::string JsonNumber::toString() const {
    std::stringstream ss;
    if (isInteger) {
        ss << integerValue;
    } else {
        ss << value;
        // 确保浮点数有小数点或指数部分
        if (ss.str().find('.') == std::string::npos && 
            ss.str().find('e') == std::string::npos && 
            ss.str().find('E') == std::string::npos) {
            ss << ".0";
        }
    }
    return ss.str();
}

// JsonBoolean类的实现
std::string JsonBoolean::toString() const {
    return value ? "true" : "false";
}

// JsonNull类的实现
std::string JsonNull::toString() const {
    return "null";
}

// ParseContext类的实现
void JsonParser::ParseContext::advance() {
    if (is->get(currentChar)) {
        column++;
        if (currentChar == '\n') {
            line++;
            column = 0;
        }
    } else {
        currentChar = '\0';
    }
}

void JsonParser::ParseContext::skipWhitespace() {
    while (!isEof() && std::isspace(static_cast<unsigned char>(currentChar))) {
        advance();
    }
}

bool JsonParser::ParseContext::match(char c) {
    skipWhitespace();
    if (!isEof() && currentChar == c) {
        advance();
        return true;
    }
    return false;
}

void JsonParser::ParseContext::expect(char c) {
    skipWhitespace();
    if (isEof() || currentChar != c) {
        std::stringstream ss;
        ss << "Expected '" << c << "' but got '" << currentChar << "'";
        throw JsonParser::ParseError(ss.str(), line, column);
    }
    advance();
}

// JsonParser类的实现
JsonValue* JsonParser::parse(const std::string& json) {
    std::istringstream iss(json);
    return parse(iss);
}

JsonValue* JsonParser::parse(std::istream& is) {
    // 释放之前的根节点
    if (root != nullptr) {
        freeJsonValue(root);
        root = nullptr;
    }
    
    ParseContext context(&is);
    
    try {
        // 解析根值
        root = parseValue(context);
        
        // 跳过根值后的空白字符
        context.skipWhitespace();
        
        // 检查是否还有剩余字符
        if (!context.isEof()) {
            throw ParseError("Unexpected characters after root value", 
                             context.line, context.column);
        }
        
        return root;
    } catch (ParseError& e) {
        // 解析错误时释放已分配的内存
        if (root != nullptr) {
            freeJsonValue(root);
            root = nullptr;
        }
        throw;
    }
}

JsonValue* JsonParser::parseValue(ParseContext& context) {
    context.skipWhitespace();
    
    if (context.isEof()) {
        throw ParseError("Unexpected end of input", context.line, context.column);
    }
    
    switch (context.currentChar) {
        case '{':
            return parseObject(context);
        case '[':
            return parseArray(context);
        case '"':
            return parseString(context);
        case '-':
        case '0': case '1': case '2': case '3': case '4':
        case '5': case '6': case '7': case '8': case '9':
            return parseNumber(context);
        case 't': case 'f':
            return parseBoolean(context);
        case 'n':
            return parseNull(context);
        default:
            throw ParseError("Unexpected character", context.line, context.column);
    }
}

JsonObject* JsonParser::parseObject(ParseContext& context) {
    JsonObject* obj = new JsonObject();
    context.expect('{');
    context.bracketStack.push('{');
    
    bool first = true;
    
    while (true) {
        context.skipWhitespace();
        
        // 检查是否为对象结束
        if (context.match('}')) {
            context.bracketStack.pop();
            break;
        }
        
        // 检查是否为键值对分隔符
        if (!first) {
            context.expect(',');
            context.skipWhitespace();
        }
        
        // 解析键
        JsonString* key = parseString(context);
        if (key == nullptr) {
            delete obj;
            throw ParseError("Expected object key", context.line, context.column);
        }
        
        context.skipWhitespace();
        context.expect(':');
        
        // 解析值
        JsonValue* value = parseValue(context);
        if (value == nullptr) {
            delete obj;
            delete key;
            throw ParseError("Expected object value", context.line, context.column);
        }
        
        // 添加键值对到对象
        obj->addMember(key->getValue(), value);
        delete key;
        
        first = false;
    }
    
    return obj;
}

JsonArray* JsonParser::parseArray(ParseContext& context) {
    JsonArray* arr = new JsonArray();
    context.expect('[');
    context.bracketStack.push('[');
    
    bool first = true;
    
    while (true) {
        context.skipWhitespace();
        
        // 检查是否为数组结束
        if (context.match(']')) {
            context.bracketStack.pop();
            break;
        }
        
        // 检查是否为元素分隔符
        if (!first) {
            context.expect(',');
            context.skipWhitespace();
        }
        
        // 解析元素
        JsonValue* element = parseValue(context);
        if (element == nullptr) {
            delete arr;
            throw ParseError("Expected array element", context.line, context.column);
        }
        
        // 添加元素到数组
        arr->addElement(element);
        
        first = false;
    }
    
    return arr;
}

JsonString* JsonParser::parseString(ParseContext& context) {
    context.expect('"');
    
    std::string str;
    
    while (true) {
        if (context.isEof()) {
            throw ParseError("Unexpected end of input in string", 
                             context.line, context.column);
        }
        
        char c = context.currentChar;
        context.advance();
        
        if (c == '"') {
            break; // 字符串结束
        } else if (c == '\\') {
            // 解析转义字符
            char escaped = parseEscapeCharacter(context);
            str += escaped;
        } else if (c < 0x20) {
            // 控制字符不允许出现在字符串中
            throw ParseError("Control character in string", 
                             context.line, context.column);
        } else {
            // 普通字符
            str += c;
        }
    }
    
    return new JsonString(str);
}

JsonNumber* JsonParser::parseNumber(ParseContext& context) {
    std::string numStr;
    
    // 解析符号
    if (context.currentChar == '-') {
        numStr += context.currentChar;
        context.advance();
    }
    
    // 解析整数部分
    if (context.currentChar == '0') {
        numStr += context.currentChar;
        context.advance();
    } else if (std::isdigit(static_cast<unsigned char>(context.currentChar))) {
        while (std::isdigit(static_cast<unsigned char>(context.currentChar))) {
            numStr += context.currentChar;
            context.advance();
        }
    } else {
        throw ParseError("Invalid number format", context.line, context.column);
    }
    
    // 解析小数部分
    if (context.currentChar == '.') {
        numStr += context.currentChar;
        context.advance();
        
        if (!std::isdigit(static_cast<unsigned char>(context.currentChar))) {
            throw ParseError("Invalid number format", context.line, context.column);
        }
        
        while (std::isdigit(static_cast<unsigned char>(context.currentChar))) {
            numStr += context.currentChar;
            context.advance();
        }
    }
    
    // 解析指数部分
    if (context.currentChar == 'e' || context.currentChar == 'E') {
        numStr += context.currentChar;
        context.advance();
        
        // 指数符号
        if (context.currentChar == '+' || context.currentChar == '-') {
            numStr += context.currentChar;
            context.advance();
        }
        
        if (!std::isdigit(static_cast<unsigned char>(context.currentChar))) {
            throw ParseError("Invalid number format", context.line, context.column);
        }
        
        while (std::isdigit(static_cast<unsigned char>(context.currentChar))) {
            numStr += context.currentChar;
            context.advance();
        }
    }
    
    // 尝试解析为整数
    try {
        size_t pos;
        int64_t intValue = std::stoll(numStr, &pos);
        if (pos == numStr.size()) {
            return new JsonNumber(intValue);
        }
    } catch (...) {
        // 解析为整数失败，尝试解析为浮点数
    }
    
    // 解析为浮点数
    try {
        double doubleValue = std::stod(numStr);
        return new JsonNumber(doubleValue);
    } catch (...) {
        throw ParseError("Invalid number format", context.line, context.column);
    }
}

JsonBoolean* JsonParser::parseBoolean(ParseContext& context) {
    if (context.currentChar == 't') {
        // 解析"true"
        context.expect('t');
        context.expect('r');
        context.expect('u');
        context.expect('e');
        return new JsonBoolean(true);
    } else if (context.currentChar == 'f') {
        // 解析"false"
        context.expect('f');
        context.expect('a');
        context.expect('l');
        context.expect('s');
        context.expect('e');
        return new JsonBoolean(false);
    } else {
        throw ParseError("Invalid boolean value", context.line, context.column);
    }
}

JsonNull* JsonParser::parseNull(ParseContext& context) {
    // 解析"null"
    context.expect('n');
    context.expect('u');
    context.expect('l');
    context.expect('l');
    return new JsonNull();
}

char JsonParser::parseEscapeCharacter(ParseContext& context) {
    if (context.isEof()) {
        throw ParseError("Unexpected end of input in escape sequence", 
                         context.line, context.column);
    }
    
    char c = context.currentChar;
    context.advance();
    
    switch (c) {
        case '"': return '"';
        case '\\': return '\\';
        case '/': return '/';
        case 'b': return '\b';
        case 'f': return '\f';
        case 'n': return '\n';
        case 'r': return '\r';
        case 't': return '\t';
        case 'u': {
            // 解析Unicode字符
            char32_t unicode = parseUnicode(context);
            
            // 将Unicode字符转换为UTF-8
            std::wstring_convert<std::codecvt_utf8<char32_t>, char32_t> converter;
            std::string utf8 = converter.to_bytes(unicode);
            
            // 只返回第一个字符（对于BMP字符）
            // 注意：这是一个简化实现，对于非BMP字符可能会有问题
            return utf8[0];
        }
        default:
            throw ParseError("Invalid escape character", context.line, context.column);
    }
}

char32_t JsonParser::parseUnicode(ParseContext& context) {
    char32_t unicode = 0;
    
    for (int i = 0; i < 4; i++) {
        if (context.isEof()) {
            throw ParseError("Unexpected end of input in Unicode sequence", 
                             context.line, context.column);
        }
        
        char c = context.currentChar;
        context.advance();
        
        int digit;
        if (std::isdigit(static_cast<unsigned char>(c))) {
            digit = c - '0';
        } else if (c >= 'a' && c <= 'f') {
            digit = 10 + (c - 'a');
        } else if (c >= 'A' && c <= 'F') {
            digit = 10 + (c - 'A');
        } else {
            throw ParseError("Invalid character in Unicode sequence", 
                             context.line, context.column);
        }
        
        unicode = (unicode << 4) | digit;
    }
    
    return unicode;
}

void JsonParser::freeJsonValue(JsonValue* value) {
    if (value == nullptr) {
        return;
    }
    
    switch (value->getType()) {
        case JsonType::OBJECT:
            delete static_cast<JsonObject*>(value);
            break;
        case JsonType::ARRAY:
            delete static_cast<JsonArray*>(value);
            break;
        case JsonType::STRING:
            delete static_cast<JsonString*>(value);
            break;
        case JsonType::NUMBER:
            delete static_cast<JsonNumber*>(value);
            break;
        case JsonType::BOOLEAN:
            delete static_cast<JsonBoolean*>(value);
            break;
        case JsonType::NULL_VALUE:
            delete static_cast<JsonNull*>(value);
            break;
    }
}
