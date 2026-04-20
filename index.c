// index.c — Staging area implementation
//
// Text format of .pes/index (one entry per line, sorted by path):
//
//   <mode-octal> <64-char-hex-hash> <mtime-seconds> <size> <path>
//
// PROVIDED functions: index_find, index_remove, index_status
// TODO functions:     index_load, index_save, index_add

#include "index.h"
#include "tree.h"   // for get_file_mode
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <dirent.h>

// ─── PROVIDED ────────────────────────────────────────────────────────────────

IndexEntry* index_find(Index *index, const char *path) {
    for (int i = 0; i < index->count; i++) {
        if (strcmp(index->entries[i].path, path) == 0)
            return &index->entries[i];
    }
    return NULL;
}

int index_status(const Index *index) {
    printf("Staged changes:\n");
    int staged_count = 0;

    for (int i = 0; i < index->count; i++) {
        printf("  staged:     %s\n", index->entries[i].path);
        staged_count++;
    }

    if (staged_count == 0) printf("  (nothing to show)\n");
    printf("\n");

    return 0;
}

int index_remove(Index *index, const char *path) {
    for (int i = 0; i < index->count; i++) {
        if (strcmp(index->entries[i].path, path) == 0) {
            int remaining = index->count - i - 1;
            if (remaining > 0)
                memmove(&index->entries[i], &index->entries[i + 1],
                        remaining * sizeof(IndexEntry));
            index->count--;
            return index_save(index);
        }
    }
    fprintf(stderr, "error: '%s' is not in the index\n", path);
    return -1;
}

// ─── TODO IMPLEMENTATION ─────────────────────────────────────────────────────

// Load index
int index_load(Index *index) {
    FILE *fp = fopen(".pes/index", "r");

    if (!fp) {
        index->count = 0;
        return 0;
    }

    index->count = 0;
    char hex[HASH_HEX_SIZE + 1];

    while (fscanf(fp, "%o %64s %ld %ld %s",
                  &index->entries[index->count].mode,
                  hex,
                  &index->entries[index->count].mtime_sec,
                  &index->entries[index->count].size,
                  index->entries[index->count].path) == 5) {

        hex_to_hash(hex, &index->entries[index->count].hash);
        index->count++;
    }

    fclose(fp);
    return 0;
}

// Compare function (ONLY ONCE, outside functions)
static int compare_index_entries(const void *a, const void *b) {
    return strcmp(((const IndexEntry *)a)->path,
                  ((const IndexEntry *)b)->path);
}

// Save index
int index_save(const Index *index) {
    char temp_path[] = ".pes/index.tmp";

    FILE *fp = fopen(temp_path, "w");
    if (!fp) return -1;

    // Use heap copy (safe)
    IndexEntry *sorted = malloc(index->count * sizeof(IndexEntry));
    if (!sorted) {
        fclose(fp);
        return -1;
    }

    memcpy(sorted, index->entries, index->count * sizeof(IndexEntry));

    qsort(sorted, index->count, sizeof(IndexEntry), compare_index_entries);

    for (int i = 0; i < index->count; i++) {
        char hex[HASH_HEX_SIZE + 1];
        hash_to_hex(&sorted[i].hash, hex);

        fprintf(fp, "%o %s %ld %ld %s\n",
                sorted[i].mode,
                hex,
                sorted[i].mtime_sec,
                sorted[i].size,
                sorted[i].path);
    }

    fflush(fp);
    fsync(fileno(fp));
    fclose(fp);

    if (rename(temp_path, ".pes/index") != 0) {
        free(sorted);
        return -1;
    }

    free(sorted);
    return 0;
}

// Add file
int index_add(Index *index, const char *path) {

    // Load index properly (NO memset)
    if (index_load(index) != 0) return -1;

    FILE *fp = fopen(path, "rb");
    if (!fp) return -1;

    fseek(fp, 0, SEEK_END);
    long size = ftell(fp);
    rewind(fp);

    void *data = malloc(size ? size : 1);
    if (!data) {
        fclose(fp);
        return -1;
    }

    if (fread(data, 1, size, fp) != (size_t)size) {
        free(data);
        fclose(fp);
        return -1;
    }

    fclose(fp);

    ObjectID id;
    if (object_write(OBJ_BLOB, data, size, &id) != 0) {
        free(data);
        return -1;
    }
    free(data);

    struct stat st;
    if (stat(path, &st) != 0) return -1;

    IndexEntry *entry = index_find(index, path);

    if (entry) {
        entry->hash = id;
        entry->mtime_sec = st.st_mtime;
        entry->size = st.st_size;
        entry->mode = get_file_mode(path);
    } else {
        if (index->count >= MAX_INDEX_ENTRIES) return -1;

        entry = &index->entries[index->count++];
        entry->hash = id;
        entry->mtime_sec = st.st_mtime;
        entry->size = st.st_size;
        entry->mode = get_file_mode(path);
        strcpy(entry->path, path);
    }

    return index_save(index);
}