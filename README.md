# SSCC-18 Validator

A command-line tool for validating SSCC-18 (Serial Shipping Container Code) barcodes.

## Overview

This tool validates SSCC-18 codes according to GS1 standards, checking:
- Code length (must be 20 digits including the Application Identifier)
- Numeric format
- Application Identifier (must be "00" for SSCC-18)
- Company prefix match against configured company ID
- Check digit calculation

## Building

Requires CMake 3.10+ and a C++17 compatible compiler.

Navigate to project root directory and run:
```bash
cmake . && make
```

The executable will be placed in `bin/validator_app`.

## Configuration

Create a `settings.ini` file in the working directory with the following parameters:

```ini
app_name "SSCC-18 Validator"
company_name "Your Company"
company_id 1234567
```

| Parameter      | Description                                      |
|----------------|--------------------------------------------------|
| `app_name`     | Application name (for display purposes)          |
| `company_name` | Your company name                                |
| `company_id`   | Your GS1 Company Prefix (7-10 digits)            |

## Usage

```bash
./bin/validator_app [options]
```

### Options

| Option | Description                                              |
|--------|----------------------------------------------------------|
| `-h`   | Display help message                                     |
| `-i`   | Run in interactive mode                                  |
| `-f`   | Specify input file path (default: `codes.txt`)           |

### Examples

Validate codes from the default file (`codes.txt`):
```bash
./bin/validator_app
```

Validate codes from a specific file:
```bash
./bin/validator_app -f /path/to/codes.txt
```

Run in interactive mode:
```bash
./bin/validator_app -i
```

## Interactive Mode

In interactive mode, you can:
- Enter SSCC-18 codes one at a time for validation
- Use `/file <path>` to validate codes from a file
- Type `exit`, `quit`, or `q` to exit
- Press `Ctrl-D` to exit

## Input File Format

The input file should contain one SSCC-18 code per line:

```
00034260311130776594
00034260311130776144
00034260311130776570
```

## Error Codes

The validator reports the following error types:

| Error           | Description                                    |
|-----------------|------------------------------------------------|
| Length          | Code is not 20 digits                          |
| Format          | Code contains non-numeric characters           |
| ApplicationId   | First two digits are not "00"                  |
| CompanyPrefix   | Company prefix doesn't match configured ID     |
| CheckSum        | Check digit validation failed                  |

## Logging

Validation logs are written to `log/sscc18_validator.log`.
