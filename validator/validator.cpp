#include "validator.h"

#include <cassert>

constexpr int MAX_LINE_LEN = 1024;

Validator::Validator(const std::string& companyId, const std::string& logPath)
    : m_companyId(companyId), m_log(logPath, std::ios::out | std::ios::trunc) {
    if (!m_log && !logPath.empty()) {
        std::cout << "Logging initialization failed with file: " << logPath << std::endl;
    }
    assert((m_companyId.length() >= 7 && m_companyId.length() <= 10) && "Company Id is wrong length");
}

bool Validator::validateSSCC18FromFile(const std::string& filePath) {
    std::string filePathTrimmed = trimWhitespace(filePath);
    std::ifstream codesFile(filePathTrimmed);
    if (!codesFile) {
        std::cout << "Failed to open codes file: " << filePathTrimmed << std::endl;
        return false;
    }

    std::string code;

    bool allOk = true;
    while (getLine(codesFile, code)) {
        allOk &= validateSSCC18Code(code);
    }
    return allOk;
}

bool Validator::validateSSCC18Code(const std::string& rawCode) {
    auto code = trimWhitespace(rawCode);

    if (code.empty()) {
        return true;
    }

    m_log << "Validating code: " << code << "\n";
    if (code.length() != 20) {
        m_statusMap.emplace(code, CodeStatus{CodeStatus::ErrorCode::Length, code,
                                             std::string("Invalid Code length: ") + std::to_string(code.length())});
        return false;
    }

    for (const auto& c : code) {
        if (c < '0' || c > '9') {
            m_statusMap.emplace(code,
                                CodeStatus{CodeStatus::ErrorCode::Format, code, std::string("Code is not numeric")});
            return false;
        }
    }

    // Check AI = 00 -> SSCC-18
    if (code[0] != '0' || code[1] != '0') {
        m_statusMap.emplace(code, CodeStatus{CodeStatus::ErrorCode::ApplicationId, code,
                                             std::string("Application Id is not \"00\" (SSCC-18)")});
        return false;
    }

    // Get Extension
    auto extensionDigit = std::stoi(code.substr(2, 1));
    m_log << "Extension digit for code " << code << " is " << extensionDigit << "\n";

    // Check companyId
    auto companyPrefixLength = m_companyId.length();

    // Check company prefix
    {
        auto companyPrefix = code.substr(3, companyPrefixLength);
        if (companyPrefix != m_companyId) {
            m_statusMap.emplace(
                code, CodeStatus{CodeStatus::ErrorCode::CompanyPrefix, code,
                                 std::string("Company prefix mismatch: ") + companyPrefix + " != " + m_companyId});
            return false;
        }
    }

    // Check serial: GS1 Company Prefix and Serial Reference is always 16 digits.
    auto serialReferenceLength = 16 - companyPrefixLength;
    auto serialReferenceStartIndex = 3 + companyPrefixLength;

    auto serialReference = code.substr(serialReferenceStartIndex, serialReferenceLength);
    m_log << "Serial Reference: " << serialReference << "\n";

    // Checksum
    auto checkSum = std::stoi(code.substr(19, 1));
    m_log << "Checksum: " << checkSum << "\n";

    auto checkSumCalculation = 0;
    for (int i = 2; i < 19; ++i) {
        auto digit = std::stoi(code.substr(i, 1));
        checkSumCalculation += digit * (i % 2) + digit * ((i + 1) % 2) * 3;
    }

    checkSumCalculation = (10 - (checkSumCalculation % 10)) % 10;
    m_log << "Calculated Checksum: " << checkSumCalculation << "\n";
    if (checkSum != checkSumCalculation) {
        m_statusMap.emplace(code, CodeStatus{CodeStatus::ErrorCode::CheckSum, code,
                                             std::string("Checksum mismatch: ") + std::to_string(checkSum) +
                                                 " != " + std::to_string(checkSumCalculation)});
        return false;
    }

    m_statusMap.emplace(code, CodeStatus{CodeStatus::ErrorCode::None, code, "Code is valid"});
    return true;
}

std::string Validator::trimWhitespace(const std::string& str) {
    auto start = str.begin();
    while (start != str.end() && std::isspace(static_cast<unsigned char>(*start))) {
        ++start;
    }

    auto end = str.end();
    while (end != start && std::isspace(static_cast<unsigned char>(*(end - 1)))) {
        --end;
    }
    return std::string(start, end);
}

const std::map<std::string, Validator::CodeStatus>& Validator::statusMap() const { return m_statusMap; }

void Validator::clearStatus() { m_statusMap.clear(); }

// Own implementation of std::getline, to prevent crash on 20GB one line file
bool Validator::getLine(std::istream& in, std::string& out) {
    out.clear();
    out.reserve(MAX_LINE_LEN);

    char c;
    while (out.size() < MAX_LINE_LEN && in.get(c)) {
        if (c == '\n') return true;
        out.push_back(c);
    }

    if (!in && out.empty()) return false;

    // Discard the rest of the line
    in.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    return true;
}
