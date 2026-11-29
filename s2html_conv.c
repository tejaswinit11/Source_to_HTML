#include <stdio.h>
#include <string.h>
#include "s2html_event.h"
#include "s2html_conv.h"

static int show_line_numbers;
static int current_line;
static int at_line_start;

void html_set_line_numbers(int enabled)
{
    show_line_numbers = enabled;
}

static void print_escaped_char(FILE *fp, char ch)
{
    switch (ch)
    {
        case '&': fputs("&amp;", fp); break;
        case '<': fputs("&lt;", fp); break;
        case '>': fputs("&gt;", fp); break;
        case '"': fputs("&quot;", fp); break;
        default: fputc(ch, fp); break;
    }
}

static void print_content(FILE *fp, const char *text, const char *class_name)
{
    while (*text != '\0')
    {
        if (at_line_start && show_line_numbers)
        {
            fprintf(fp, "<span class=\"line-number\">%4d </span>", current_line);
            current_line++;
        }

        if (class_name != NULL)
            fprintf(fp, "<span class=\"%s\">", class_name);

        while (*text != '\0' && *text != '\n')
        {
            print_escaped_char(fp, *text);
            text++;
        }

        if (*text == '\n')
        {
            print_escaped_char(fp, *text);
            text++;
            at_line_start = 1;
            if (class_name != NULL)
                fputs("</span>", fp);
        }
        else
        {
            at_line_start = 0;
            if (class_name != NULL)
                fputs("</span>", fp);
        }
    }
}

void html_begin(FILE *dest_fp, int type)
{
    (void)type;
    current_line = 1;
    at_line_start = 1;
    fprintf(dest_fp, "<!DOCTYPE html>\n<html lang=\"en\">\n<head>\n");
    fprintf(dest_fp, "<meta charset=\"UTF-8\">\n<title>Source to HTML</title>\n");
    fprintf(dest_fp, "<style>body{background:#f3f3f3}pre{white-space:pre-wrap;font-family:monospace}.reserved_key1{color:green}.reserved_key2{color:goldenrod}.comment{color:blue}.preprocess_dir{color:purple}.header_file{color:red}.string{color:magenta}.numeric_constant{color:brown}.ascii_char{color:firebrick}.line-number{display:inline-block;width:4em;color:#777;border-right:1px solid #bbb;margin-right:1em;padding-right:.5em;text-align:right}</style>\n");
    fprintf(dest_fp, "</head>\n<body>\n<pre>\n");
}

void html_end(FILE *dest_fp, int type)
{
    (void)type;
    fprintf(dest_fp, "</pre>\n</body>\n</html>\n");
}

void source_to_html(FILE *fp, pevent_t *event)
{
    const char *class_name = NULL;

    switch (event->type)
    {
        case PEVENT_PREPROCESSOR_DIRECTIVE: class_name = "preprocess_dir"; break;
        case PEVENT_MULTI_LINE_COMMENT:
        case PEVENT_SINGLE_LINE_COMMENT: class_name = "comment"; break;
        case PEVENT_STRING: class_name = "string"; break;
        case PEVENT_HEADER_FILE: class_name = "header_file"; break;
        case PEVENT_NUMERIC_CONSTANT: class_name = "numeric_constant"; break;
        case PEVENT_RESERVE_KEYWORD:
            class_name = (event->property == RES_KEYWORD_DATA) ? "reserved_key1" : "reserved_key2";
            break;
        case PEVENT_ASCII_CHAR: class_name = "ascii_char"; break;
        case PEVENT_REGULAR_EXP:
        case PEVENT_EOF:
        case PEVENT_NULL:
        default:
            print_content(fp, event->data, NULL);
            return;
    }

    if (event->type == PEVENT_HEADER_FILE && event->property == STD_HEADER_FILE)
    {
        char header_text[PEVENT_DATA_SIZE + 3];
        size_t len = (size_t)event->length;
        if (len > PEVENT_DATA_SIZE - 3)
            len = PEVENT_DATA_SIZE - 3;
        header_text[0] = '<';
        memcpy(header_text + 1, event->data, len);
        header_text[len + 1] = '>';
        header_text[len + 2] = '\0';
        print_content(fp, header_text, class_name);
    }
    else
    {
        print_content(fp, event->data, class_name);
    }
}
