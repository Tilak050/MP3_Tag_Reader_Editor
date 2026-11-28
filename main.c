#include <stdio.h>
#include <string.h>
#include "view.h"
#include "edit.h"

static void print_usage(const char *program)
{
    printf("Usage:\n");
    printf("  %s -v <file.mp3>       View MP3 tags\n", program);
    printf("  %s -e -t <file.mp3>    Edit title\n", program);
    printf("  %s -e -A <file.mp3>    Edit artist\n", program);
    printf("  %s -e -a <file.mp3>    Edit album\n", program);
    printf("  %s -e -y <file.mp3>    Edit year\n", program);
    printf("  %s -e -c <file.mp3>    Edit genre\n", program);
    printf("  %s -e -C <file.mp3>    Edit comment\n", program);
}

int main(int argc, char *argv[])
{
    if (argc == 3 && strcmp(argv[1], "-v") == 0)
    {
        view_mp3_tags(argv[2]);
        return 0;
    }

    if (argc == 4 && strcmp(argv[1], "-e") == 0)
    {
        const char *tag = NULL;

        if (strcmp(argv[2], "-t") == 0)
            tag = "TIT2";
        else if (strcmp(argv[2], "-A") == 0)
            tag = "TPE1";
        else if (strcmp(argv[2], "-a") == 0)
            tag = "TALB";
        else if (strcmp(argv[2], "-y") == 0)
            tag = "TDRC";
        else if (strcmp(argv[2], "-c") == 0)
            tag = "TCON";
        else if (strcmp(argv[2], "-C") == 0)
            tag = "COMM";

        if (tag == NULL)
        {
            fprintf(stderr, "Invalid tag option: %s\n", argv[2]);
            print_usage(argv[0]);
            return 1;
        }

        edit_mp3_tag(argv[3], (char *)tag);
        return 0;
    }

    print_usage(argv[0]);
    return 1;
}
