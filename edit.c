#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include "edit.h"

static uint32_t get_synchsafe_size(const unsigned char size[4])
{
    return ((uint32_t)(size[0] & 0x7F) << 21) |
           ((uint32_t)(size[1] & 0x7F) << 14) |
           ((uint32_t)(size[2] & 0x7F) << 7) |
           (uint32_t)(size[3] & 0x7F);
}

static void put_synchsafe_size(unsigned char size[4], uint32_t value)
{
    size[0] = (unsigned char)((value >> 21) & 0x7F);
    size[1] = (unsigned char)((value >> 14) & 0x7F);
    size[2] = (unsigned char)((value >> 7) & 0x7F);
    size[3] = (unsigned char)(value & 0x7F);
}

void edit_mp3_tag(char *filename, char *tag)
{
    FILE *fp = fopen(filename, "rb");
    unsigned char header[10];
    unsigned char *body = NULL;
    unsigned char *audio = NULL;
    unsigned char *new_body = NULL;
    FILE *out = NULL;
    char *temp_name = NULL;
    char new_data[100];
    long file_size;
    long audio_position;
    long audio_size;
    uint32_t old_tag_size;
    uint32_t old_frame_size = 0;
    uint32_t new_frame_size;
    uint32_t new_tag_size;
    uint32_t position = 0;
    uint32_t frame_position = UINT32_MAX;
    uint32_t after_position;
    uint32_t after_size;
    uint32_t prefix_size;
    int adding_frame = 0;
    int success = 1;
    size_t filename_len;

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

    old_tag_size = get_synchsafe_size(header + 6);
    if (old_tag_size > 0x0FFFFFFF)
    {
        fprintf(stderr, "Invalid ID3 tag size\n");
        fclose(fp);
        return;
    }

    body = malloc(old_tag_size ? old_tag_size : 1);
    if (body == NULL)
    {
        fprintf(stderr, "Memory allocation failed\n");
        fclose(fp);
        return;
    }

    if (fread(body, 1, old_tag_size, fp) != old_tag_size)
    {
        fprintf(stderr, "Unable to read MP3 tags\n");
        goto cleanup;
    }

    audio_position = 10L + (long)old_tag_size;
    if (fseek(fp, 0, SEEK_END) != 0 || (file_size = ftell(fp)) < audio_position)
    {
        fprintf(stderr, "Invalid MP3 file size\n");
        goto cleanup;
    }

    audio_size = file_size - audio_position;
    if (fseek(fp, audio_position, SEEK_SET) != 0)
    {
        fprintf(stderr, "Unable to seek to audio data\n");
        goto cleanup;
    }

    audio = malloc(audio_size ? (size_t)audio_size : 1);
    if (audio == NULL)
    {
        fprintf(stderr, "Memory allocation failed\n");
        goto cleanup;
    }
    if (fread(audio, 1, (size_t)audio_size, fp) != (size_t)audio_size)
    {
        fprintf(stderr, "Unable to read audio data\n");
        goto cleanup;
    }
    fclose(fp);
    fp = NULL;

    printf("Enter New tag value: ");
    fflush(stdout);
    if (fgets(new_data, sizeof(new_data), stdin) == NULL)
    {
        fprintf(stderr, "Invalid input\n");
        goto cleanup;
    }
    new_data[strcspn(new_data, "\r\n")] = '\0';
    if (new_data[0] == '\0')
    {
        fprintf(stderr, "Tag value cannot be empty\n");
        goto cleanup;
    }
    if (strchr(new_data, '\n') != NULL || strlen(new_data) > 95)
    {
        fprintf(stderr, "Tag value is too long (maximum 95 bytes)\n");
        goto cleanup;
    }

    while (position + 10U <= old_tag_size)
    {
        uint32_t current_size;
        if (body[position] == 0)
            break;
        current_size = get_synchsafe_size(body + position + 4);
        if (current_size > old_tag_size - position - 10U)
            break;
        if (memcmp(body + position, tag, 4) == 0)
        {
            frame_position = position;
            old_frame_size = current_size;
            break;
        }
        position += 10U + current_size;
    }

    if (frame_position == UINT32_MAX)
    {
        if (strcmp(tag, "TCON") == 0 || strcmp(tag, "TDRC") == 0)
        {
            frame_position = position;
            old_frame_size = 0;
            adding_frame = 1;
        }
        else
        {
            fprintf(stderr, "Requested tag not found\n");
            goto cleanup;
        }
    }

    prefix_size = strcmp(tag, "COMM") == 0 ? 5U : 1U;
    if (prefix_size + strlen(new_data) > 0x0FFFFFFFU)
    {
        fprintf(stderr, "Tag value is too large\n");
        goto cleanup;
    }
    new_frame_size = prefix_size + (uint32_t)strlen(new_data);
    if (adding_frame)
        new_tag_size = old_tag_size + 10U + new_frame_size;
    else
        new_tag_size = old_tag_size - 10U - old_frame_size + 10U + new_frame_size;

    if (new_tag_size > 0x0FFFFFFFU)
    {
        fprintf(stderr, "Tag is too large\n");
        goto cleanup;
    }

    new_body = calloc(new_tag_size ? new_tag_size : 1, 1);
    if (new_body == NULL)
    {
        fprintf(stderr, "Memory allocation failed\n");
        goto cleanup;
    }

    after_position = adding_frame ? frame_position : frame_position + 10U + old_frame_size;
    after_size = old_tag_size - after_position;
    memcpy(new_body, body, frame_position);
    memcpy(new_body + frame_position, tag, 4);
    put_synchsafe_size(new_body + frame_position + 4, new_frame_size);
    if (!adding_frame)
        memcpy(new_body + frame_position + 8, body + frame_position + 8, 2);

    new_body[frame_position + 10] = 0; /* ISO-8859-1 text encoding */
    if (strcmp(tag, "COMM") == 0)
    {
        memcpy(new_body + frame_position + 11, "eng", 3);
        new_body[frame_position + 14] = 0;
    }
    memcpy(new_body + frame_position + 10 + prefix_size, new_data, strlen(new_data));
    memcpy(new_body + frame_position + 10 + new_frame_size, body + after_position, after_size);

    filename_len = strlen(filename);
    temp_name = malloc(filename_len + 5);
    if (temp_name == NULL)
    {
        fprintf(stderr, "Memory allocation failed\n");
        goto cleanup;
    }
    snprintf(temp_name, filename_len + 5, "%s.tmp", filename);

    out = fopen(temp_name, "wb");
    if (out == NULL)
    {
        fprintf(stderr, "Unable to create temporary file\n");
        goto cleanup;
    }

    put_synchsafe_size(header + 6, new_tag_size);
    if (fwrite(header, 1, sizeof(header), out) != sizeof(header) ||
        fwrite(new_body, 1, new_tag_size, out) != new_tag_size ||
        fwrite(audio, 1, (size_t)audio_size, out) != (size_t)audio_size)
        success = 0;
    if (fclose(out) != 0)
        success = 0;
    out = NULL;

    if (success && rename(temp_name, filename) == 0)
        printf("Tag updated successfully!\n");
    else
    {
        fprintf(stderr, "Unable to save MP3 file\n");
        remove(temp_name);
    }

cleanup:
    if (fp != NULL)
        fclose(fp);
    if (out != NULL)
        fclose(out);
    free(temp_name);
    free(body);
    free(audio);
    free(new_body);
}
