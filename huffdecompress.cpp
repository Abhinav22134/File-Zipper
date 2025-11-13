#include <iostream>
#include <unordered_map>
#include <string>
#include <cstdio>
using namespace std;

// Convert a decimal number to its 8-bit binary representation
string dectobin(int decimal) {
    string s = "";
    for (int i = 7; i >= 0; i--) {
        s += (decimal >> i & 1) ? '1' : '0';
    }
    return s;
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        cout << "Usage: d.exe <input file> [output file]\n";
        return 1;
    }

    string in = argv[1];
    string out;

    // If output path is passed from Flask
    if (argc >= 3) {
        out = argv[2];
    } else {
        out = in.substr(0, in.find("-compressed")) + "-decompressed";
    }

    FILE *input = fopen(in.c_str(), "rb");
    if (!input) {
        cout << "Error: Could not open input file.\n";
        return 2;
    }

    // Read file extension size and extension first
    char buff[1];
    fread(buff, 1, 1, input);
    int fsize = buff[0] - '0';
    string file_ext = "";

    // Read file extension
    while (fsize--) {
        fread(buff, 1, 1, input);
        if (buff[0] == '\0') break;
        file_ext += buff[0];
    }

    // Skip null terminator after extension
    fread(buff, 1, 1, input);

    // Ensure correct output file extension
    if (out.find("." + file_ext) == string::npos) {
        out += "." + file_ext;
    }

    FILE *output = fopen(out.c_str(), "w");
    if (!output) {
        cout << "Error: Could not create output file.\n";
        fclose(input);
        return 3;
    }

    unordered_map<string, char> decode_map;
    string s = "";
    int flag = 0;

    // --- Read Huffman Table ---
    while (true) {
        fread(buff, 1, 1, input);
        if (feof(input)) break;
        if (buff[0] == '\0') {
            // End of map reached
            if (!s.empty()) {
                decode_map[s.substr(1)] = s[0];
                s.clear();
            }
            fread(buff, 1, 1, input); // peek next
            if (buff[0] == '\0') break; // double null means end of table
            else {
                fseek(input, -1, SEEK_CUR); // rewind one byte
                continue;
            }
        } else {
            s += buff[0];
        }

        // Each entry = (char + code + '\0')
        if (buff[0] == '\0' && s.size() > 1) {
            decode_map[s.substr(1)] = s[0];
            s = "";
        }
    }

    // --- Read padding info ---
    fread(buff, 1, 1, input);
    int padding = buff[0] - '0';
    fread(buff, 1, 1, input); // skip null
    fread(buff, 1, 1, input); // skip null

    // --- Read encoded data ---
    int decimal;
    s = "";
    while (fread(buff, 1, 1, input)) {
        decimal = buff[0];
        s += dectobin(decimal);
    }

    if (padding > 0 && padding < (int)s.size())
        s = s.substr(padding);

    string temp = "";
    for (char bit : s) {
        temp += bit;
        if (decode_map.find(temp) != decode_map.end()) {
            fputc(decode_map[temp], output);
            temp = "";
        }
    }

    fclose(input);
    fclose(output);

    cout << "✅ Decompression complete: " << out << endl;
    return 0;
}
