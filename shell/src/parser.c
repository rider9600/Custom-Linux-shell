#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include "parser.h"
static const char *p;
static void skip_ws()
{
    while (*p && isspace(*p)) // skips the whitespaces
    {
        p++;
    }
}
static int match_char(char c)
{
    skip_ws();
    if (*p == c)
    {
        printf("[match_char] Matched '%c'\n", c);
        p++;
        return 1;
    }
    return 0;
}
static int name()
{
    skip_ws();
    const char *start = p;
    while (*p && !strchr("|&><; \t\r\n", *p))
        p++;
    if (p > start)
    {
        printf("[name] Matched: '%.*s'\n", (int)(p - start), start);
        return 1;
    }
    p = start;
    return 0;
}
static int input()
{
    const char *save = p;
    skip_ws();
    if (match_char('<'))
    {
        if (name())
            return 1;
    }
    p = save;
    return 0;
}
static int output()
{
    const char *save = p;
    skip_ws();
    if (match_char('>'))
    {
        if (*p == '>')
            p++; // handle >>
        if (name())
            return 1;
    }
    p = save;
    return 0;
}
static int atomic()
{
    const char *save = p;
    if (!name())
    {
        p = save;
        return 0;
    }
    while (1)
    {
        const char *loop_save = p;
        if (name() || input() || output())
            continue;
        p = loop_save;
        break;
    }
    return 1;
}
static int cmd_group()
{
    const char *save = p;
    if (!atomic())
    {
        p = save;
        return 0;
    }
    while (1)
    {
        const char *loop_save = p;
        if (match_char('|'))
        {
            if (!atomic())
            {
                p = save;
                return 0;
            }
        }
        else
        {
            p = loop_save;
            break;
        }
    }
    return 1;
}
static int shell_cmd()
{
    const char *save = p;
    if (!cmd_group())
    {
        p = save;
        return 0;
    }
    while (1)
    {
        skip_ws();
        if (*p == ';')
        {
            p++;
            if(!cmd_group())
            {
                p = save;
                return 0;
            }
            continue;
        }
        if (*p == '&')
        {
            if(*(p + 1)=='\0')
            {
                p++;
                break;
            }
            p++;
            if (!cmd_group())
            {
                p = save;
                return 0;
            }
            continue;
        }
        break;
    }
    skip_ws();
    return *p == '\0';
}
int parse_shell_cmd(const char *input)
{
    p = input;
    return shell_cmd();
}
