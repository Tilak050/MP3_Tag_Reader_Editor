#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include "view.h"

static uint32_t get_synchsafe_size(const unsigned char size[4])
{
    return ((uint32_t)(size[0] & 0x7F) << 21) |
           ((uint32_t)(size[1] & 0x7F) << 14) |
           ((uint32_t)(size[2] & 0x7F) << 7) |
           (uint32_t)(size[3] & 0x7F);
}

static void copy_text(char *destination, size_t capacity,
                      const unsigned char *source, size_t length)
{
    size_t copy_length = length < capacity - 1 ? length : capacity - 1;
    memcpy(destination, source, copy_length);
    destination[copy_length] = '\0';
}

void view_mp3_tags(char *filename)
{
    FILE *fp = fopen(filename, "rb");
    unsigned char header[10];
    uint32_t tag_size;
    uint32_t position = 0;
    char title[100] = "(not set)";
    char artist[100] = "(not set)";
    char album[100] = "(not set)";
    char year[20] = "(not set)";
    char genre[100] = "(not set)";
    char comment[200] = "(not set)";

    if (fp == NULL)
    {
        fprintf(stderr, "Unable to open file: %s\n", filename);
        return;
    }
    if (fread(header, 1, sizeof(header), fp) != sizeof(header) ||
        memcmp(header, "ID3", 3) != 0 || header[3] != 4 || header[5] != 0)
    {
        fprintf(stderr, "Unsupported ID3 format (expected ID3v2.4 without tag-level flags)\n");
        fclose(fp);
        return;
    }

    tag_size = get_synchsafe_size(header + 6);
    if (tag_size > 0x0FFFFFFFU)
    {
        fprintf(stderr, "Invalid ID3 tag size\n");
        fclose(fp);
        return;
    }

    while (position + 10U <= tag_size)
    {
        char frame[5];
        unsigned char frame_size_bytes[4];
        unsigned char flags[2];
        unsigned char *data;
        uint32_t data_size;

        if (fread(frame, 1, 4, fp) != 4)
            break;
        frame[4] = '\0';
        if (frame[0] == '\0')
            break;
        if (fread(frame_size_bytes, 1, 4, fp) != 4 ||
            fread(flags, 1, 2, fp) != 2)
            break;
        data_size = get_synchsafe_size(frame_size_bytes);
        if (data_size > tag_size - position - 10U)
            break;

        if (data_size == 0)
        {
            position += 10U;
            continue;
        }
        data = malloc((size_t)data_size);
        if (data == NULL)
            break;
        if (fread(data, 1, data_size, fp) != data_size)
        {
            free(data);
            break;
        }
        position += 10U + data_size;

        if (frame[0] == 'T' && data_size > 1 && data[0] == 0)
        {
            if (strcmp(frame, "TIT2") == 0)
                copy_text(title, sizeof(title), data + 1, data_size - 1);
            else if (strcmp(frame, "TPE1") == 0)
                copy_text(artist, sizeof(artist), data + 1, data_size - 1);
            else if (strcmp(frame, "TALB") == 0)
                copy_text(album, sizeof(album), data + 1, data_size - 1);
            else if (strcmp(frame, "TYER") == 0 || strcmp(frame, "TDRC") == 0)
                copy_text(year, sizeof(year), data + 1, data_size - 1);
            else if (strcmp(frame, "TCON") == 0)
                copy_text(genre, sizeof(genre), data + 1, data_size - 1);
        }
        else if (strcmp(frame, "COMM") == 0 && data_size > 5 && data[0] == 0)
        {
            size_t text_position = 4;
            while (text_position < data_size && data[text_position] != 0)
                ++text_position;
            if (text_position < data_size)
                copy_text(comment, sizeof(comment), data + text_position + 1,
                          data_size - text_position - 1);
        }
        free(data);
    }

    printf("\n------------------ MP3 TAG DETAILS ------------------\n\n");
    printf("ID3 Version :  ID3v2.%u.%u\n\n", header[3], header[4]);
    printf("Title       :  %s\n\n", title);
    printf("Artist      :  %s\n\n", artist);
    printf("Album       :  %s\n\n", album);
    printf("Year        :  %s\n\n", year);
    printf("Genre       :  %s\n\n", genre);
    printf("Comment     :  %s\n\n", comment);
    printf("-----------------------------------------------------\n");
    fclose(fp);
}
