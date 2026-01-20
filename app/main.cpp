#include <unistd.h>
#include <validator.h>

#include <fstream>
#include <iostream>

#include "../common/colors.h"

constexpr std::string_view DEFAULT_CODES_FILE = "codes.txt";

struct Args {
    bool help = false;
    bool interactiveMode = false;
    std::string codesFilePath = DEFAULT_CODES_FILE.data();
};

struct Settings {
    std::string appName;
    std::string companyName;
    std::string companyId;
};

Args g_args = {};
Settings g_settings = {};
constexpr std::string_view g_logPath = "log/sscc18_validator.log";

void printUsage() {
    printf(
        "SSCC-18 validator\n"
        "  options:\n"
        "    -i...interactive mode\n"
        "    -f...file: validate codes from file (default: %s)\n"
        "    -h...help: print usage\n"
        "\n",
        DEFAULT_CODES_FILE.data());
}

bool parseArgs(int argc, char** argv) {
    for (int opt; (opt = getopt(argc, argv, "hif:")) != -1;) {
        switch (opt) {
            case 'h':
                g_args.help = true;
                printUsage();
                return true;
            case 'i':
                g_args.interactiveMode = true;
                break;
            case 'f':
                g_args.codesFilePath = optarg;
                break;
            default:
                std::cout << "Invalid argument: " << static_cast<char>(opt) << std::endl;
                return false;
        }
    }
    return true;
}

void skipWhitespace(const std::string& str, int& i) {
    while (i < str.length()) {
        switch (str[i]) {
            case ' ':
            case '\t':
            case '\n':
            case '\r':
                ++i;
                continue;
            default:
                return;
        }
    }
}

std::string extractWord(const std::string& str, int& i) {
    std::string word;
    while (i < str.length()) {
        switch (str[i]) {
            case ' ':
            case '\t':
            case '\n':
            case '\r':
                return word;
            default:
                word += str[i++];
                break;
        }
    }
    return word;
}

std::string extractStringOrWord(const std::string& str, int& i) {
    std::string result;
    bool isString = false;

    if (i < str.length() && str[i] == '"') {
        ++i;
        isString = true;
    }

    if (isString) {
        while (i < str.length()) {
            switch (str[i]) {
                case '"':
                    return result;
                default:
                    result += str[i++];
                    break;
            }
        }
    } else {
        while (i < str.length()) {
            switch (str[i]) {
                case ' ':
                case '\t':
                case '\n':
                case '\r':
                    return result;
                default:
                    result += str[i++];
            }
        }
    }

    return result;
}

bool readIni() {
    std::ifstream iniFile("settings.ini");
    if (!iniFile.is_open()) {
        return false;
    }
    std::string currentLine;
    while (Validator::getLine(iniFile, currentLine)) {
        int i = 0;
        skipWhitespace(currentLine, i);
        std::string key = extractWord(currentLine, i);
        skipWhitespace(currentLine, i);
        std::string value = extractStringOrWord(currentLine, i);
        if (key == "app_name") {
            g_settings.appName = value;
        } else if (key == "company_name") {
            g_settings.companyName = value;
        } else if (key == "company_id") {
            g_settings.companyId = value;
        } else {
            return false;
        }
    }
    return true;
}

bool validateIni() {
    if (g_settings.companyId.empty() || g_settings.appName.empty() || g_settings.companyName.empty() || g_settings.companyId.length() < 7 || g_settings.companyId.length() > 10) {
        return false;
    }
    return true;
}

void printStatuses(const std::map<std::string, Validator::CodeStatus>& statusMap) {
    for (const auto& [k, v] : statusMap) {
        auto keyDisplay = k.size() > 20 ? k.substr(0, 20) + "..." : k;
        std::cout << "  code: " << std::left << std::setw(24) << keyDisplay
                  << "  status: " << ((uint8_t)v.errorCode ? RED : GREEN) << v.message << RESET << "\n";
    }
    std::cout << std::flush;
}

void validateFromFile(Validator& v, const std::string& filePath) {
    if (v.validateSSCC18FromFile(filePath)) {
        std::cout << GREEN << "All codes are valid SSCC-18" << RESET << std::endl;
    } else {
        std::cout << RED << "There were Errors validating SSCC-18 codes" << RESET << "\n";
        printStatuses(v.statusMap());
    }
    v.clearStatus();
}

void interactiveMode(Validator& v) {
    std::cout << GREEN << "Interactive Mode" << RESET << "\n";
    std::cout << "Press <Ctrl-D> to exit, or write exit, quit or q" << "\n";
    std::cout << "Input codes to validate" << "\n";
    std::cout << "Commands: /file {file path}" << "\n";

    std::string currentInput;
    while (true) {
        std::cout << "> " << std::flush;
        if (!Validator::getLine(std::cin, currentInput)) {
            std::cout << std::endl;
            break;
        }

        if (currentInput.empty()) {
            continue;
        }

        if (currentInput == "exit" || currentInput == "quit" || currentInput == "q") {
            break;
        }

        if (currentInput.length() > 6 && currentInput.at(0) == '/') {
            if (currentInput.substr(0, 5) == "/file") {
                std::string filePath = currentInput.substr(6);
                validateFromFile(v, filePath);
            }
            continue;
        }

        bool ok = v.validateSSCC18Code(currentInput);
        if (ok) {
            std::cout << GREEN << "Code " << RESET << currentInput << GREEN << " is valid" << RESET << std::endl;
        } else {
            std::cout << RED << "Error validating SSCC-18 code:" << RESET << std::endl;
            printStatuses(v.statusMap());
        }

        v.clearStatus();
    }

    std::cout << "Exiting Interactive Mode" << std::endl;
}

int main(int argc, char** argv) {
    if (!parseArgs(argc, argv)) {
        std::cerr << "Error while parsing arguments" << std::endl;
        return 1;
    }

    if (g_args.help) {
        return 0;
    }

    if (!readIni()) {
        std::cerr << "Error while reading ini file" << std::endl;
        return 2;
    }

    if (!validateIni()) {
        std::cerr << "Ini file is not valid. Ensure all parameters are set and correct. "
                     "Closing program."
                  << std::endl;
        return 3;
    }

    Validator v(g_settings.companyId, g_logPath.data());

    if (g_args.interactiveMode) {
        interactiveMode(v);
    } else {
        validateFromFile(v, g_args.codesFilePath);
    }

    return 0;
}
