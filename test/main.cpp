#include <validator.h>

#include <cassert>
#include <iostream>

#include "../common/colors.h"

int g_testsRan = 0;
int g_testsFailed = 0;
std::vector<std::string> g_failedTests;

void printStatuses(const std::map<std::string, Validator::CodeStatus>& statusMap) {
    for (const auto& [k, v] : statusMap) {
        auto keyDisplay = k.size() > 20 ? k.substr(0, 20) + "..." : k;
        std::cout << "  code: " << std::left << std::setw(24) << keyDisplay
                  << "  status: " << ((uint8_t)v.errorCode ? RED : GREEN) << v.message << RESET << "\n";
    }
    std::cout << std::flush;
}

bool testCode(Validator& v, const std::string& code, const std::string& testName) {
    ++g_testsRan;
    if (!v.validateSSCC18Code(code)) {
        ++g_testsFailed;
        g_failedTests.emplace_back(testName);
        printStatuses(v.statusMap());
        v.clearStatus();
        return false;
    }
    return true;
}

// clang-format off
bool testCodeForError(Validator& v,
                      const std::string& code,
                      Validator::CodeStatus::ErrorCode ec,
                      const std::string& testName) {
    // clang-format on
    ++g_testsRan;
    if (v.validateSSCC18Code(code)) {
        ++g_testsFailed;
        g_failedTests.emplace_back(testName);
        printStatuses(v.statusMap());
        v.clearStatus();
        return false;
    }

    if (v.statusMap().at(code).errorCode != ec) {
        std::cout << "Error code mismatch, expected: " << std::to_string((uint8_t)ec)
                  << ", got:" << std::to_string((uint8_t)v.statusMap().at(code).errorCode) << "\n";
        ++g_testsFailed;
        g_failedTests.emplace_back(testName);
        printStatuses(v.statusMap());
        v.clearStatus();
        return false;
    }
    v.clearStatus();
    return true;
}

bool testCorrect() {
    std::string companyId = "112211229";
    std::string extensionDigit = "0";

    std::string prefix = "00" + extensionDigit + companyId;

    // clang-format off
    std::array<std::string, 5> correctCodes = {
        prefix + "12345677",
        prefix + "99325791",
        prefix + "90325707",
        prefix + "91325713",
        prefix + "92325729",
    };
    // clang-format on

    Validator v(companyId, "log/testCorrect.log");
    for (const auto& code : correctCodes) {
        if (!testCode(v, code, "testCorrect")) {
            return false;
        }
    }

    return true;
}

bool testAI() {
    std::string companyId = "112211229";
    std::string extensionDigit = "0";

    std::string suffix = extensionDigit + companyId + "99325791";

    std::array<std::string, 5> wrongAICodes = {
        "01" + suffix, "02" + suffix, "03" + suffix, "12" + suffix, "99" + suffix,
    };

    Validator v(companyId, "log/testAI.log");
    for (const auto& code : wrongAICodes) {
        if (!testCodeForError(v, code, Validator::CodeStatus::ErrorCode::ApplicationId, "testAI")) {
            return false;
        }
    }

    return true;
}

bool testFormat() {
    std::string companyId = "112211220";
    std::string extensionDigit = "0";

    std::string prefix = "00" + extensionDigit + companyId;

    std::array<std::string, 5> correctCodes = {
        prefix + "12a45677", prefix + "b9325791", "aaasdfasdfasdfasdfss", prefix + "9132571x", prefix + "9232572i",
    };

    Validator v(companyId, "log/testFormat.log");
    for (const auto& code : correctCodes) {
        if (!testCodeForError(v, code, Validator::CodeStatus::ErrorCode::Format, "testFormat")) {
            return false;
        }
    }

    return true;
}

bool testFromFile() {
    std::string companyId = "34260311";
    std::string filePath = "test/codes.txt";

    Validator v(companyId, "log/testFromFile.log");
    ++g_testsRan;
    if (!v.validateSSCC18FromFile(filePath)) {
        ++g_testsFailed;
        g_failedTests.emplace_back("testFromFile");
        printStatuses(v.statusMap());
        v.clearStatus();
        return false;
    }

    return true;
}

bool testCodeLength() {
    std::array<std::string, 7> wrongLengthCodes = {
        "1",
        "12",
        "1234567890123456789",                                                                                   // 19
        "123456789012345678901",                                                                                 // 21
        "1234567890123456789012",                                                                                // 22
        "0012893712893712938172398127391827319283712983712983712983719287398127983712983712983781212312312300",  // 100
        "00128937128937129381723981273918273192837129837129837129837192873981279837129837129837812123123123000012893712"
        "89371293817239812739182731928371298371298371298371928739812798371298371298378121231231230000128937128937129381"
        "72398127391827319283712983712983712983719287398127983712983712983781212312312300001289371289371293817239812739"
        "18273192837129837129837129837192873981279837129837129837812123123123000012893712893712938172398127391827319283"
        "71298371298371298371928739812798371298371298378121231231230000128937128937129381723981273918273192837129837129"
        "83712983719287398127983712983712983781212312312300001289371289371293817239812739182731928371298371298371298371"
        "92873981279837129837129837812123123123000012893712893712938172398127391827319283712983712983712983719287398127"
        "98371298371298378121231231230000128937128937129381723981273918273192837129837129837129837192873981279837129837"
        "12983781212312312300001289371289371293817239812739182731928371298371298371298371928739812798371298371298378121"
        "23123123000012893712893712938172398127391827319283712983712983712983719287398127983712983712983781212312312300"
        "00128937128937129381723981273918273192837129837129837129837192873981279837129837129837812123123123000012893712"
        "893712938172398127391827319283712983712983712983719287398127983712983712983781212312312300",  // 1300
    };

    Validator v("1111111111", "log/testCodeLength.log");
    for (const auto& code : wrongLengthCodes) {
        if (!testCodeForError(v, code, Validator::CodeStatus::ErrorCode::Length, "testCodeLength")) {
            return false;
        }
    }

    return true;
}

bool testCompanyId() {
    std::string companyId1 = "111111111";
    std::string companyId2 = "222222222";
    std::string extensionDigit = "0";

    std::string prefix = "00" + extensionDigit + companyId1;

    // clang-format off
    std::array<std::string, 5> correctCodes = {
        prefix + "12345677",
        prefix + "99325791",
        prefix + "90325707",
        prefix + "91325713",
        prefix + "92325729",
    };
    // clang-format on

    Validator v(companyId2, "log/testCompanyId.log");
    for (const auto& code : correctCodes) {
        if (!testCodeForError(v, code, Validator::CodeStatus::ErrorCode::CompanyPrefix, "testCompanyId")) {
            return false;
        }
    }

    return true;
}

int main(int argc, char** argv) {
    bool ok = true;

    ok &= testCorrect();
    ok &= testAI();
    ok &= testFormat();
    ok &= testFromFile();
    ok &= testCodeLength();
    ok &= testCompanyId();

    if (ok) {
        std::cout << GREEN << "All " << std::to_string(g_testsRan) << " tests passed successfully" << RESET
                  << std::endl;
        return 0;
    } else {
        std::cout << RED << std::to_string(g_testsFailed) << " tests failed out of " << std::to_string(g_testsRan)
                  << "\n";
        for (const auto& testName : g_failedTests) {
            std::cout << testName << "  ";
        }
        std::cout << RESET << std::endl;
        return 1;
    }
    return 0;
}
