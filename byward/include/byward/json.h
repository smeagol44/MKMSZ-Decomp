#ifndef BYWARD_JSON_H
#define BYWARD_JSON_H
/* JSON files that people write by hand: read once, checked, and every
 * complaint names a line. Comments and trailing commas are not JSON. */
#include <stdbool.h>
#include <stddef.h>

typedef enum { JSON_NULL, JSON_BOOL, JSON_NUMBER, JSON_TEXT, JSON_LIST, JSON_OBJECT } JsonKind;
typedef struct Json {
    JsonKind kind;
    int line;
    const char *key;  /* in an object, else NULL */
    const char *text; /* JSON_TEXT, UTF-8 */
    double number;    /* JSON_NUMBER, and 1 or 0 for JSON_BOOL */
    struct Json *first, *next;
    unsigned count;   /* of a list or an object */
} Json;
typedef struct {
    Json *root; /* NULL: `error` says why */
    char error[96];
    void *memory;
} JsonFile;

/* The text is copied and needs no end mark. Keys may not repeat. */
JsonFile json_read(const char *text, size_t size);
void json_free(JsonFile *file);
/* NULL if there is none, or if `object` is not an object. */
const Json *json_get(const Json *object, const char *key);
const Json *json_at(const Json *list, unsigned index);
/* The text under a key, or `other`. */
const char *json_text(const Json *object, const char *key, const char *other);

/* The other direction: UTF-8 as a JSON text with its quotes, ended with a
 * zero. Bytes that are no UTF-8 become question marks. Returns the length
 * that it needs without the zero, like snprintf; a text that has no room is
 * left empty. */
size_t json_quote(char *out, size_t room, const char *text);
#endif
