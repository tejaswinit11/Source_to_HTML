#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include "s2html_event.h"

#define WORD_BUFF_SIZE 100

static pevent_t event_data;
static int include_header_expected;

static char *res_kwords_data[] = {
    "const", "volatile", "extern", "auto", "register", "static", "signed",
    "unsigned", "short", "long", "double", "char", "int", "float",
    "struct", "union", "enum", "void", "typedef", "_Bool", "", NULL
};

static char *res_kwords_non_data[] = {
    "goto", "return", "continue", "break", "if", "else", "for", "while",
    "do", "switch", "case", "default", "sizeof", "inline", "restrict", "", NULL
};

static int is_reserved_keyword(const char *word)
{
    int i;
    for (i = 0; res_kwords_data[i] != NULL && res_kwords_data[i][0] != '\0'; i++)
        if (strcmp(res_kwords_data[i], word) == 0)
            return RES_KEYWORD_DATA;

    for (i = 0; res_kwords_non_data[i] != NULL && res_kwords_non_data[i][0] != '\0'; i++)
        if (strcmp(res_kwords_non_data[i], word) == 0)
            return RES_KEYWORD_NON_DATA;

    return 0;
}

static pevent_t *set_event(pevent_e type, int property, const char *text, int length)
{
    int i;
    if (length >= PEVENT_DATA_SIZE)
        length = PEVENT_DATA_SIZE - 1;
    for (i = 0; i < length; i++)
        event_data.data[i] = text[i];
    event_data.data[length] = '\0';
    event_data.length = length;
    event_data.type = type;
    event_data.property = property;
    return &event_data;
}

static int is_word_start(int ch)
{
    return isalpha((unsigned char)ch) || ch == '_';
}

static int is_word_char(int ch)
{
    return isalnum((unsigned char)ch) || ch == '_';
}

pevent_t *get_parser_event(FILE *fp)
{
    static char buffer[PEVENT_DATA_SIZE];
    int ch, next, len, property;
    char word[WORD_BUFF_SIZE];

    ch = fgetc(fp);
    if (ch == EOF)
        return set_event(PEVENT_EOF, 0, "", 0);

    /* Keep header names separate so they can have their own color. */
    if (include_header_expected && !isspace((unsigned char)ch))
    {
        include_header_expected = 0;
        if (ch == '<')
        {
            len = 0;
            while ((ch = fgetc(fp)) != EOF && ch != '>' && len < PEVENT_DATA_SIZE - 1)
                buffer[len++] = (char)ch;
            if (ch == '>')
                return set_event(PEVENT_HEADER_FILE, STD_HEADER_FILE, buffer, len);
            if (ch == EOF)
                return set_event(PEVENT_HEADER_FILE, STD_HEADER_FILE, buffer, len);
        }
        else if (ch == '"')
        {
            buffer[0] = '"';
            len = 1;
            while ((ch = fgetc(fp)) != EOF && len < PEVENT_DATA_SIZE - 2)
            {
                buffer[len++] = (char)ch;
                if (ch == '"' && buffer[len - 2] != '\\')
                    break;
            }
            return set_event(PEVENT_HEADER_FILE, USER_HEADER_FILE, buffer, len);
        }
        else
        {
            ungetc(ch, fp);
        }
    }

    /* Comments */
    if (ch == '/')
    {
        next = fgetc(fp);
        if (next == '/')
        {
            buffer[0] = '/'; buffer[1] = '/'; len = 2;
            while ((ch = fgetc(fp)) != EOF && ch != '\n' && len < PEVENT_DATA_SIZE - 2)
                buffer[len++] = (char)ch;
            if (ch == '\n') buffer[len++] = '\n';
            return set_event(PEVENT_SINGLE_LINE_COMMENT, 0, buffer, len);
        }
        if (next == '*')
        {
            buffer[0] = '/'; buffer[1] = '*'; len = 2;
            while ((ch = fgetc(fp)) != EOF && len < PEVENT_DATA_SIZE - 2)
            {
                buffer[len++] = (char)ch;
                if (ch == '/')
                {
                    if (len >= 2 && buffer[len - 2] == '*')
                        break;
                }
            }
            return set_event(PEVENT_MULTI_LINE_COMMENT, 0, buffer, len);
        }
        if (next != EOF) ungetc(next, fp);
        buffer[0] = '/';
        return set_event(PEVENT_REGULAR_EXP, 0, buffer, 1);
    }

    /* Preprocessor directives. #include is split so the header is colored too. */
    if (ch == '#')
    {
        len = 0;
        buffer[len++] = '#';
        while ((ch = fgetc(fp)) != EOF && isspace((unsigned char)ch) && ch != '\n' && len < 20)
            buffer[len++] = (char)ch;
        while (ch != EOF && is_word_char(ch) && len < 30)
        {
            buffer[len++] = (char)ch;
            ch = fgetc(fp);
        }
        buffer[len] = '\0';
        if (ch != EOF) ungetc(ch, fp);
        if (strstr(buffer, "include") != NULL)
        {
            include_header_expected = 1;
            return set_event(PEVENT_PREPROCESSOR_DIRECTIVE, 0, buffer, len);
        }
        while ((ch = fgetc(fp)) != EOF && ch != '\n' && len < PEVENT_DATA_SIZE - 2)
            buffer[len++] = (char)ch;
        if (ch == '\n') buffer[len++] = '\n';
        return set_event(PEVENT_PREPROCESSOR_DIRECTIVE, 0, buffer, len);
    }

    /* Strings and character constants. */
    if (ch == '"' || ch == '\'')
    {
        int quote = ch;
        len = 0;
        buffer[len++] = (char)ch;
        while ((ch = fgetc(fp)) != EOF && len < PEVENT_DATA_SIZE - 2)
        {
            buffer[len++] = (char)ch;
            if (ch == quote && buffer[len - 2] != '\\')
                break;
        }
        return set_event(quote == '"' ? PEVENT_STRING : PEVENT_ASCII_CHAR, 0, buffer, len);
    }

    /* Words: keywords are colored, other identifiers remain normal. */
    if (is_word_start(ch))
    {
        len = 0;
        word[len++] = (char)ch;
        while ((ch = fgetc(fp)) != EOF && is_word_char(ch) && len < WORD_BUFF_SIZE - 1)
            word[len++] = (char)ch;
        if (ch != EOF) ungetc(ch, fp);
        word[len] = '\0';
        property = is_reserved_keyword(word);
        if (property != 0)
            return set_event(PEVENT_RESERVE_KEYWORD, property, word, len);
        return set_event(PEVENT_REGULAR_EXP, 0, word, len);
    }

    /* Numeric constants, including simple decimal/hex/exponent forms. */
    if (isdigit((unsigned char)ch))
    {
        len = 0;
        buffer[len++] = (char)ch;
        while ((ch = fgetc(fp)) != EOF &&
               (isalnum((unsigned char)ch) || ch == '.' || ch == '_') &&
               len < PEVENT_DATA_SIZE - 2)
            buffer[len++] = (char)ch;
        if (ch != EOF) ungetc(ch, fp);
        return set_event(PEVENT_NUMERIC_CONSTANT, 0, buffer, len);
    }

    /* Any other character is emitted unchanged. */
    buffer[0] = (char)ch;
    return set_event(PEVENT_REGULAR_EXP, 0, buffer, 1);
}
