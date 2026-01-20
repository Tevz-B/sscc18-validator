#pragma once
#include <string>
#include <map>

#include <fstream>
#include <iostream>

class Validator {
   public:

    struct CodeStatus {
        enum class ErrorCode : uint8_t {
            None = 0,
            Length,
            Format,
            ApplicationId,
            CompanyPrefix,
            CheckSum,
        };

        ErrorCode errorCode = ErrorCode::None;
        std::string code;
        std::string message;
    };

    Validator() = delete;
    explicit Validator(const std::string & companyId, const std::string& logPath = "");

    bool validateSSCC18FromFile(const std::string& filePath);
    bool validateSSCC18Code(const std::string& code);
    static std::string trimWhitespace(const std::string& str);
    static bool getLine(std::istream& in, std::string& out);

    const std::map<std::string, CodeStatus> & statusMap() const;
    void clearStatus();

   private:

    std::string m_companyId;
    std::map<std::string, CodeStatus> m_statusMap;
    std::ofstream m_log;
};
