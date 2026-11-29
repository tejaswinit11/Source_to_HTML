#include <stdio.h>
#include <string.h>
#include "s2html_event.h"
#include "s2html_conv.h"

void display_help(void)
{
    printf("\n");
    printf("====================================================\n");
    printf("             SOURCE TO HTML CONVERTER               \n");
    printf("====================================================\n");
    printf(" USAGE:\n");
    printf(" ./s2html <input.c> [output.html] [-n]\n");
    printf("----------------------------------------------------\n");
    printf(" OPTIONS:\n");
    printf(" input.c     : C source file to convert\n");
    printf(" output.html : Name of the generated HTML file\n");
    printf(" -n          : Display line numbers\n");
    printf(" -h, --help  : Display this help information\n");
    printf("----------------------------------------------------\n");
    printf(" EXAMPLES:\n");
    printf(" 1. ./s2html test.c\n");
    printf("    Generates test.c.html\n\n");
    printf(" 2. ./s2html test.c result.html\n");
    printf("    Generates result.html\n\n");
    printf(" 3. ./s2html test.c result.html -n\n");
    printf("    Generates HTML with line numbers\n");
    printf("----------------------------------------------------\n");
}

void display_error(const char *message)
{
    printf("\n");
    printf("+--------------------------------------------------+\n");
    printf("|                       ERROR                      |\n");
    printf("+--------------------------------------------------+\n");
    printf("| %-48s |\n", message);
    printf("+--------------------------------------------------+\n");
    printf("| Use './s2html --help' for instructions.          |\n");
    printf("+--------------------------------------------------+\n\n");
}

int main(int argc, char *argv[])
{
    FILE *source_fp, *dest_fp;
    pevent_t *event;
    char dest_file[256];
    const char *output_name = NULL;
    int line_numbers = 0;
    int i;
    size_t name_len;

    if (argc == 2 &&
        (strcmp(argv[1], "-h") == 0 ||
         strcmp(argv[1], "--help") == 0))
    {
        display_help();
        return 0;
    }

    if (argc < 2)
    {
        display_help();
        return 1;
    }

    for (i = 2; i < argc; i++)
    {
        if (strcmp(argv[i], "-n") == 0)
        {
            line_numbers = 1;
        }
        else if (strcmp(argv[i], "-h") == 0 ||
                 strcmp(argv[i], "--help") == 0)
        {
            display_help();
            return 0;
        }
        else if (output_name == NULL)
        {
            output_name = argv[i];
        }
        else
        {
            printf("Error: unknown option '%s'.\n", argv[i]);
            printf("Use './s2html --help' for instructions.\n");
            return 1;
        }
    }

    source_fp = fopen(argv[1], "r");

    if (source_fp == NULL)
    {
        char error_message[256];

        snprintf(error_message, sizeof(error_message),
                "Cannot open input file: %.20s", argv[1]);

        display_error(error_message);
        return 2;
    }

    if (output_name != NULL)
    {
        name_len = strlen(output_name);

        if (name_len >= 5 &&
            strcmp(output_name + name_len - 5, ".html") == 0)
        {
            snprintf(dest_file, sizeof(dest_file), "%s", output_name);
        }
        else
        {
            snprintf(dest_file, sizeof(dest_file), "%s.html", output_name);
        }
    }
    else
    {
        snprintf(dest_file, sizeof(dest_file), "%s.html", argv[1]);
    }

    dest_fp = fopen(dest_file, "w");

    if (dest_fp == NULL)
    {
        printf("Error: cannot create output file '%s'.\n", dest_file);
        fclose(source_fp);
        return 3;
    }

    html_set_line_numbers(line_numbers);
    html_begin(dest_fp, HTML_OPEN);

    do
    {
        event = get_parser_event(source_fp);
        source_to_html(dest_fp, event);
    } while (event->type != PEVENT_EOF);

    html_end(dest_fp, HTML_CLOSE);

    fclose(source_fp);
    fclose(dest_fp);

    printf("\n");
    printf("====================================================\n");
    printf(" Conversion completed successfully!\n");
    printf(" Output file: %s\n", dest_file);
    printf(" Line numbers: %s\n",
           line_numbers ? "Enabled" : "Disabled");
    printf("====================================================\n\n");

    return 0;
}