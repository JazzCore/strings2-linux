#pragma execution_character_set( "utf-8" )

#include "stdafx.h"
#include "cxxopts.hpp"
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

using namespace std;

int main(int argc, char* argv[])
{
	// Process the flags	
	STRING_OPTIONS options;

	char* filter = NULL;

	bool flag_help = false;
	bool flag_version = false;
	bool piped_input = !isatty( fileno( stdin ) );
	bool flag_recursive = false;
	unsigned long long read_offset = 0;

	vector<string> input_paths;

	if( argc <= 1 && !piped_input )
		flag_help = true;
		
	for( int i = 1; i < argc; i++ )
	{
		if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-help") == 0 || strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--h") == 0)
			flag_help = true;
		if (strcmp(argv[i], "--version") == 0 || strcmp(argv[i], "-version") == 0 || strcmp(argv[i], "-v") == 0)
			flag_version = true;
		else if (strcmp(argv[i], "-f") == 0)
			options.print_filename = true;
		else if (strcmp(argv[i], "-F") == 0)
			options.print_filepath = true;
		else if (strcmp(argv[i], "-r") == 0)
			flag_recursive = true;
		else if (strcmp(argv[i], "-o") == 0) {
			std::stringstream sst(argv[i + 1]);
			sst >> read_offset;
		}
		else if (strcmp(argv[i], "-t") == 0)
			options.print_string_type = true;
		else if (strcmp(argv[i], "-s") == 0)
			options.print_span = true;
		else if (strcmp(argv[i], "-e") == 0)
			options.escape_new_lines = true;
		else if (strcmp(argv[i], "-json") == 0)
		{
			options.print_json = true;
		}
		else if (strcmp(argv[i], "-a") == 0)
		{
			// Both all strings. Interesting and not interesting
			options.print_interesting = true;
			options.print_not_interesting = true;
		}
		else if (strcmp(argv[i], "-ni") == 0)
		{
			// Only not interesting
			options.print_interesting = false;
			options.print_not_interesting = true;
		}
		else if (strcmp(argv[i], "-utf") == 0 || strcmp(argv[i], "-utf8") == 0)
		{
			options.print_utf8 = true;
			options.print_wide_string = false;
		}
		else if (strcmp(argv[i], "-w") == 0 || strcmp(argv[i], "-wide") == 0)
		{
			options.print_utf8 = false;
			options.print_wide_string = true;
		}
		else if (strcmp(argv[i], "-b") == 0)
		{
			if (i + 1 < argc)
			{
				// Try to parse the byte range 'start(:end)'
				size_t start = 0;
				size_t end = 0;
				std::stringstream sst(argv[i + 1]);
				if (!(sst >> start))
				{
					fprintf(stderr, "Failed to parse -b argument start. It should be followed by a single or pair of numbers:\n\teg. 'strings2 *.exe -b 6:106'\n");
					exit(0);
				}

				if (!sst.eof())
				{
					if (sst.get() == ':')
					{
						if (!(sst >> end))
						{
							fprintf(stderr, "Failed to parse -b argument end. It should be followed by a single or pair of numbers:\n\teg. 'strings2 *.exe -b 6:106'\n");
							exit(0);
						}
						if (!sst.eof())
						{
							fprintf(stderr, "Failed to parse -b argument expected end of options after end. It should be followed by a single or pair of numbers:\n\teg. 'strings2 *.exe -b 6:106'\n");
							exit(0);
						}
					}
					else
					{
						fprintf(stderr, "Failed to parse -b argument expected end of options after start. It should be followed by a single or pair of numbers:\n\teg. 'strings2 *.exe -b 6:106'\n");
						exit(0);
					}
				}

				if ( end > 0 && end < start )
				{
					fprintf(stderr, "Failed to parse -b argument expected due to invalid specified range. It should be followed by a single or pair of numbers:\n\teg. 'strings2 *.exe -b 6:106'\n");
					exit(0);
				}

				options.offset_start = start;
				options.offset_end = end;
				i++;
			}
			else
			{
				fprintf(stderr, "Failed to parse -b argument missing start and end. It should be followed by a single or pair of numbers:\n\teg. 'strings2 *.exe -b 6:106'\n");
				exit(0);
			}
		}
		else if (strcmp(argv[i],"-") == 0 )
		{
			if(  i + 1 < argc )
			{
				// Try to parse the number of characters
				int result = atoi(argv[i+1]);
				if( result >= 3 )
				{
					options.min_chars = result;
				}else{
					fprintf(stderr,"Failed to parse -l argument. The string size must be 3 or larger:\n\teg. 'strings2 *.exe -l 6'\n");
					exit(0);
				}
				i++;
			}else{
				fprintf(stderr,"Failed to parse -l argument. It must be followed by a number:\n\teg. 'strings2 *.exe -l 6'\n");
				exit(0);
			}
		}
		else {
			input_paths.push_back(argv[i]);
		}
	}

	if ( flag_help ) {
		// Print help page
		printf("Strings2 extracts all unicode/ascii strings from binary data. On top of the classical strings approach, this version decodes multilingual strings (eg Chinese, Russian, etc) and uses a ML model to suppress noisy uninteresting strings.\n\n");
		printf("Example Usage:\n");
		printf("\tstrings2 malware.exe\n");
		printf("\tstrings2 *.exe > strings.txt\n");
		printf("\tstrings2 ./files/*.exe > strings.txt\n");
		printf("\tstrings2 -pid 419 > process_strings.txt\n");
		printf("\tstrings2 -f -s -pid 0x1a3 > process_strings.txt\n");
		printf("\tstrings2 -system > all_process_strings.txt\n");
		printf("\ttype abcd.exe | strings2 > out.txt\n\n");
		printf("\ttype abcd.exe | strings2 | findstr /i SearchForThisString\n\n");
		printf("\tstrings2 malware.exe -json > strings.json\n");
		printf("Flags:\n");
		// printf(" -r\n\tRecursively process subdirectories.\n");
		printf(" -f\n\tPrints the filename/processname for each string.\n");
		printf(" -F\n\tPrints the full path and filename for each string.\n");
		printf(" -s\n\tPrints the file offset or memory address span\n\tof each string.\n");
		printf(" -t\n\tPrints the string type for each string. UTF8,\n\tor WIDE_STRING.\n");
		printf(" -o OFFSET\n\tAdd passed offset value to all found strings offsets (-s option).\n\tUseful when passing chunks of one file in multiple threads via stdin\n");
		printf(" -wide\n\tPrints only WIDE_STRING strings that are encoded\n\tas two bytes per character.\n");
		printf(" -utf\n\tPrints only UTF8 encoded strings.\n");
		printf(" -a\n\tPrints both interesting and not interesting strings.\n\tDefault only prints interesting non-junk strings.\n");
		printf(" -ni\n\tPrints only not interesting strings. Default only\n\tprints interesting non-junk strings.\n");
		printf(" -e\n\tEscape new line characters.\n");
		printf(" -l [numchars]\n\tMinimum number of characters that is a valid string.\n\tDefault is 4.\n");
		printf(" -b [start](:[end])\n\tScan only the specified byte range for strings.\n");
		printf(" -json\n\tWrites output as json. Many flags are ignored in this mode.\n");
	}
	else if (flag_version) {
		printf("strings2 v%s\n", STRINGS2_VERSION);
	}
	else {
		// Create the string parser object
		string_parser* parser = new string_parser(options);

		if (piped_input) {
			// Set "stdin" to have binary mode:
			// int result = setmode( fileno( stdin ) );
			// if( result == -1 )
			// 	fprintf(stderr, "Failed to set piped data mode to binary but will continue with processing of piped data." );

			FILE* fh = fdopen(fileno(stdin), "rb");

			if( fh != NULL )
			{
				// Process the piped input
				parser->parse_stream(fh, "piped data", "piped data", read_offset);
				fclose(fh);
			}else{
				// Error
				fprintf(stderr, "Invalid stream. Error opening the piped input: %s.\n", strerror(errno));
			}
		}
		else if (input_paths.size() > 0) {
			for (string path : input_paths) {
				// Processes the specified file for strings
				FILE* fh = fopen( path.c_str(), "rb" );
				if( fh != NULL )
				{
					parser->parse_stream(fh, std::filesystem::path(path).filename(), path, read_offset);
					fclose(fh);
				}
				else {
					// Error
					fprintf(stderr, "Error opening file %s: %s.\n", path.c_str(), strerror(errno));
				}
			}	
		}
		
		// Cleanup the string parser
		delete parser;
	}
	

	return 0;
}

