// test_features.cpp
// Test program for JSON formatter features
// This file tests all the required functionality of the JSON formatter.

#include "json-formatter.h"
#include <iostream>
#include <string>
#include <sstream>

int main() {
    std::cout << "=== JSON Formatter Feature Tests ===\n\n";

    // Test data
    std::string testJson = "{\"name\":\"JSON Formatter\",\"version\":1.0,\"features\":[\"formatting\",\"validation\",\"compression\"],\"options\":{\"indent\":2,\"color\":true},\"stats\":{\"success\":99,\"fail\":1}}", 
    
    std::cout << "1. Basic Formatting Test:\n";
    std::cout << "-----------------------\n";
    
    JSONFormatter formatter(JSONFormatter::Options(true, 2, false, false, true, true, false));
    std::string formatted = formatter.format(testJson);
    
    std::cout << "Formatted JSON:\n" << formatted << "\n\n";

    std::cout << "2. Compression Test:\n";
    std::cout << "--------------------\n";
    
    JSONFormatter compactFormatter(JSONFormatter::Options(false, 0, false, true, false, false, false));
    std::string compressed = compactFormatter.format(testJson);
    
    std::cout << "Compressed JSON:\n" << compressed << "\n";
    std::cout << "Original length: " << testJson.length() << "\n";
    std::cout << "Compressed length: " << compressed.length() << "\n";
    std::cout << "Compression ratio: " << (1.0 - static_cast<double>(compressed.length()) / testJson.length()) * 100 << "%\n\n";

    std::cout << "3. Custom Indentation Test:\n";
    std::cout << "----------------------------\n";
    
    for (int indent = 1; indent <= 4; indent++) {
        JSONFormatter indentFormatter(JSONFormatter::Options(true, indent, false, false, false, false, false));
        std::string indentResult = indentFormatter.format(testJson);
        
        std::cout << "Indentation: " << indent << " spaces\n";
        std::cout << "------------" << "\n";
        std::cout << indentResult << "\n\n";
    }

    std::cout << "4. Tab Indentation Test:\n";
    std::cout << "------------------------\n";
    
    JSONFormatter tabFormatter(JSONFormatter::Options(true, 1, true, 1, false, false, false));
    std::string tabResult = tabFormatter.format(testJson);
    
    std::cout << "Tab indentation:\n";
    std::cout << "----------------\n";
    std::cout << tabResult << "\n\n";

    std::cout << "5. Key Sorting Test:\n";
    std::cout << "--------------------\n";
    
    JSONFormatter sortFormatter(JSONFormatter::Options(true, 2, false, false, false, false, true));
    std::string sorted = sortFormatter.format(testJson);
    
    std::cout << "Sorted keys:\n";
    std::cout << "------------\n";
    std::cout << sorted << "\n\n";

    std::cout << "6. Syntax Validation Test:\n";
    std::cout << "--------------------------\n";
    
    // Test valid JSON
    std::string validJson = "{\"key\":\"value\",\"number\":42}";
    std::string error;
    bool isValid = JSONFormatter::validate(validJson, error);
    std::cout << "Valid JSON - " << (isValid ? "PASS" : "FAIL") << "\n";
    
    // Test invalid JSON
    std::string invalidJson = "{\"key\":\"value\",\"number\":42";  // Missing closing }