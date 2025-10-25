#pragma execution_character_set( "utf-8" )

#include "stdafx.h"
#include "string_parser.h"
#include <sys/types.h>
#include "dirent.h"
#include <errno.h>
#include <vector>
#include <string>
#include <iostream>
#include <stdio.h>
#include <unistd.h>
#include <fcntl.h>
#include <string>
#include <filesystem>
#include <getopt.h>

using namespace std;

static struct option long_options[] = {
    {"all", no_argument, 0, 'a'},
    {"not-interesting", no_argument, 0, 'n'},
    {"wide", no_argument, 0, 'w'},
    {"utf", no_argument, 0, 'u'},
    {"json", no_argument, 0, 'j'},
    {"print-file-name", no_argument, 0, 'f'},
    {"print-file-path", no_argument, 0, 'F'},
    {"print-span", no_argument, 0, 's'},
    {"print-string-type", no_argument, 0, 't'},
    {"offset", required_argument, 0, 'o'},
    {"escape-new-lines", no_argument, 0, 'e'},
    {"min-chars", required_argument, 0, 'l'},
    {"byte-range", required_argument, 0, 'b'},
    {"help", no_argument, 0, 'h'},
    {"version", no_argument, 0, 'v'},
    {0, 0, 0, 0}
};

int main(int argc, char* argv[])
{
    STRING_OPTIONS options;
    bool flag_help = false;
    bool flag_version = false;
    bool piped_input = !isatty(fileno(stdin));
    unsigned long long read_offset = 0;
    vector<string> input_paths;

    int opt;
    int option_index = 0;

    while ((opt = getopt_long(argc, argv, "anwujfFsto:el:b:hv", long_options, &option_index)) != -1) {
        switch (opt) {
            case 'a':
                options.print_interesting = true;
                options.print_not_interesting = true;
                break;
            case 'n':
                options.print_interesting = false;
                options.print_not_interesting = true;
                break;
            case 'w':
                options.print_utf8 = false;
                options.print_wide_string = true;
                break;
            case 'u':
                options.print_utf8 = true;
                options.print_wide_string = false;
                break;
            case 'j':
                options.print_json = true;
                break;
            case 'f':
                options.print_filename = true;
                break;
            case 'F':
                options.print_filepath = true;
                break;
            case 's':
                options.print_span = true;
                break;
            case 't':
                options.print_string_type = true;
                break;
            case 'o':
                {
                    stringstream sst(optarg);
                    sst >> read_offset;
                }
                break;
            case 'e':
                options.escape_new_lines = true;
                break;
            case 'l':
                {
                    int result = atoi(optarg);
                    if (result >= 3) {
                        options.min_chars = result;
                    } else {
                        fprintf(stderr, "Failed to parse -l argument. The string size must be 3 or larger:\n\teg. 'strings2 -l 6 FILENAME'\n");
                        exit(1);
                    }
                }
                break;
            case 'b':
                {
                    string arg = optarg;
                    size_t colon_pos = arg.find(':');
                    size_t start = 0;
                    size_t end = 0;
                    
                    if (colon_pos == string::npos) {
                        stringstream sst(arg);
                        if (!(sst >> start)) {
                            fprintf(stderr, "Failed to parse -b argument. It should be followed by a single or pair of numbers:\n\teg. 'strings2 -b 6:106 FILENAME'\n");
                            exit(1);
                        }
                    } else {
                        string start_str = arg.substr(0, colon_pos);
                        string end_str = arg.substr(colon_pos + 1);
                        stringstream sst_start(start_str);
                        stringstream sst_end(end_str);
                        if (!(sst_start >> start) || !(sst_end >> end)) {
                            fprintf(stderr, "Failed to parse -b argument. It should be followed by a single or pair of numbers:\n\teg. 'strings2 -b 6:106 FILENAME'\n");
                            exit(1);
                        }
                        if (end > 0 && end < start) {
                            fprintf(stderr, "Failed to parse -b argument due to invalid specified range. It should be followed by a single or pair of numbers:\n\teg. 'strings2 -b 6:106 FILENAME'\n");
                            exit(1);
                        }
                    }
                    options.offset_start = start;
                    options.offset_end = end;
                }
                break;
            case 'h':
                flag_help = true;
                break;
            case 'v':
                flag_version = true;
                break;
            case '?':
                exit(1);
            default:
                break;
        }
    }

    for (int i = optind; i < argc; i++) {
        input_paths.push_back(argv[i]);
    }

    if (argc <= 1 && !piped_input) {
        flag_help = true;
    }

    if (flag_help) {
		printf("Usage: strings2 [option(s)] [file(s)]\n");
        printf("  Strings2 extracts all unicode/ascii strings from binary [file(s)] (stdin by default).\n");
		printf("  On top of the classical strings approach, this version decodes multilingual strings (eg Chinese, Russian, etc) and uses a ML model to suppress noisy uninteresting strings.\n\n");
        printf("Flags:\n");
        printf(" -f, --print-file-name        Print the filename for each string\n");
        printf(" -F, --print-file-path        Print the full path and filename for each string\n");
        printf(" -s, --print-span             Print the file offset span of each string\n");
        printf(" -o, --offset OFFSET          Add offset to all found string offsets. Useful when passing chunks of one file in multiple threads via stdin\n");
		printf(" -a, --all                    Print both interesting and not interesting strings\n");
        printf(" -n, --not-interesting        Print only not interesting strings\n");
        printf(" -w, --wide                   Print only wide strings\n");
        printf(" -u, --utf                    Print only UTF-8 strings\n");
        printf(" -t, --print-string-type      Print the string type\n");
        printf(" -j, --json                   Write output as JSON\n");
       	printf(" -e, --escape-new-lines       Escape new line characters\n");
        printf(" -l, --min-chars NUM          Minimum number of characters (default: 4)\n");
        printf(" -b, --byte-range RANGE       Scan only the specified byte range (start[:end])\n");
        printf(" -h, --help                   Display this help\n");
        printf(" -v, --version                Display version information\n");
    } else if (flag_version) {
        printf("strings2 v%s\n", STRINGS2_VERSION);
    } else {
        string_parser* parser = new string_parser(options);

        if (input_paths.size() > 0) {
            for (string path : input_paths) {
                FILE* fh = fopen(path.c_str(), "rb");
                if (fh != NULL) {
                    parser->parse_stream(fh, std::filesystem::path(path).filename(), path, read_offset);
                    fclose(fh);
                } else {
                    fprintf(stderr, "Error opening file %s: %s.\n", path.c_str(), strerror(errno));
                }
            }
        } else if (piped_input) {
            FILE* fh = fdopen(fileno(stdin), "rb");
            if (fh != NULL) {
                parser->parse_stream(fh, "piped data", "piped data", read_offset);
                fclose(fh);
            } else {
                fprintf(stderr, "Invalid stream. Error opening the piped input: %s.\n", strerror(errno));
            }
        } else {
            fprintf(stderr, "No input files specified and no data piped to stdin.\n");
        }
        delete parser;
    }

    return 0;
}

