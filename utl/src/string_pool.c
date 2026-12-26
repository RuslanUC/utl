#include <stdlib.h>

#include "string_pool.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "string_view.h"
#include "constants.h"

#if UTL_USE_STRING_POOL

#if UTL_STRING_POOL_MUTEX
#include <threads.h>

static mtx_t pool_mutex;
static once_flag pool_once = ONCE_FLAG_INIT;
static void pool_lock_init(void) {
    mtx_init(&pool_mutex, mtx_recursive);
}
#endif

#define UTL_STRING_POOL_STRUCT_NONDATA_SIZE (sizeof(size_t) + sizeof(void*) + sizeof(void*))
#define UTL_STRING_POOL_OBJECTS_PER_PAGE 8

#define UTL_STRING_POOL_SMALL_SIZE (256)

#define UTL_STRING_POOL_MEDIUM_SIZE (64 * 1024)

#define UTL_STRING_POOL_BIG_SIZE (UTL_MAX_STRING_LENGTH + 1)

#define UTL_STRING_POOL_STRUCTS(NAME, DATA_SIZE) struct utl_StringPoolPage##NAME; \
    typedef struct utl_StringPoolObject##NAME { \
        struct utl_StringPoolPage##NAME* page; \
        struct utl_StringPoolObject##NAME* next; \
        size_t length; \
        char data[DATA_SIZE]; \
    } utl_StringPoolObject##NAME; \
    typedef struct utl_StringPoolPage##NAME { \
        size_t max_size; \
        size_t free_objects; \
        struct utl_StringPoolPage##NAME* next; \
        utl_StringPoolObject##NAME* objects; \
    } utl_StringPoolPage##NAME;

UTL_STRING_POOL_STRUCTS(Base, 0)

UTL_STRING_POOL_STRUCTS(Small, UTL_STRING_POOL_SMALL_SIZE)
static utl_StringPoolPageSmall* small_current_page = NULL;
static utl_StringPoolObjectSmall* small_free_list = NULL;

UTL_STRING_POOL_STRUCTS(Medium, UTL_STRING_POOL_MEDIUM_SIZE)
static utl_StringPoolPageMedium* medium_current_page = NULL;
static utl_StringPoolObjectMedium* medium_free_list = NULL;

UTL_STRING_POOL_STRUCTS(Big, UTL_STRING_POOL_BIG_SIZE)
static utl_StringPoolPageBig* big_current_page = NULL;
static utl_StringPoolObjectBig* big_free_list = NULL;

static inline void utl_StringPool_maybe_alloc_new_page(utl_StringPoolPageBase** current_page_p, utl_StringPoolObjectBase** free_list_p, size_t object_size) {
    utl_StringPoolPageBase* current_page = *current_page_p;
    utl_StringPoolObjectBase* free_list = *free_list_p;

    if (free_list != NULL)
        return;

    utl_StringPoolPageBase* next_page = current_page;
    current_page = malloc(sizeof(utl_StringPoolPageBase) + object_size * UTL_STRING_POOL_OBJECTS_PER_PAGE);
    current_page->max_size = object_size - sizeof(utl_StringPoolObjectBase);
    current_page->free_objects = UTL_STRING_POOL_OBJECTS_PER_PAGE;
    current_page->next = next_page;
    current_page->objects = (utl_StringPoolObjectBase*)(current_page + 1);

    for (size_t i = 0; i < UTL_STRING_POOL_OBJECTS_PER_PAGE; ++i) {
        utl_StringPoolObjectBase* obj = (utl_StringPoolObjectBase*)((char*)current_page->objects + i * object_size);
        obj->page = current_page;
        obj->next = free_list;
        free_list = obj;
    }

    *current_page_p = current_page;
    *free_list_p = free_list;
}

utl_StringView utl_StringPool_alloc(size_t size) {
    if (size > UTL_MAX_STRING_LENGTH) {
        return (utl_StringView){
            .size = 0,
            .data = NULL,
        };
    }

    ++size; // Because we need to add extra \0 to the end of string

#if UTL_STRING_POOL_MUTEX
    call_once(&pool_once, pool_lock_init);
    mtx_lock(&pool_mutex);
#endif

    utl_StringPoolObjectBase* string = NULL;
    if(size <= UTL_STRING_POOL_SMALL_SIZE) {
        utl_StringPool_maybe_alloc_new_page(
            (utl_StringPoolPageBase**)&small_current_page,
            (utl_StringPoolObjectBase**)&small_free_list,
            sizeof(utl_StringPoolObjectSmall));

        string = (utl_StringPoolObjectBase*)small_free_list;
        small_free_list = small_free_list->next;
    } else if(size <= UTL_STRING_POOL_MEDIUM_SIZE) {
        utl_StringPool_maybe_alloc_new_page(
            (utl_StringPoolPageBase**)&medium_current_page,
            (utl_StringPoolObjectBase**)&medium_free_list,
            sizeof(utl_StringPoolObjectMedium));

        string = (utl_StringPoolObjectBase*)medium_free_list;
        medium_free_list = medium_free_list->next;
    } else if(size <= UTL_STRING_POOL_BIG_SIZE) {
        utl_StringPool_maybe_alloc_new_page(
            (utl_StringPoolPageBase**)&big_current_page,
            (utl_StringPoolObjectBase**)&big_free_list,
            sizeof(utl_StringPoolObjectBig));

        string = (utl_StringPoolObjectBase*)big_free_list;
        big_free_list = big_free_list->next;
    } else {
#if UTL_STRING_POOL_MUTEX
        mtx_unlock(&pool_mutex);
#endif
        return (utl_StringView){
            .size = 0,
            .data = NULL,
        };
    }
    --string->page->free_objects;
    string->length = size;

#if UTL_STRING_POOL_MUTEX
    mtx_unlock(&pool_mutex);
#endif

    --size;

    const utl_StringView ret = {
        .size = size,
        .data = string->data,
    };

    ret.data[size] = '\0';
    return ret;
}

void utl_StringPool_free(const utl_StringView string) {
    utl_StringPoolObjectBase* obj = (utl_StringPoolObjectBase*)string.data - 1;

#if UTL_STRING_POOL_MUTEX
    call_once(&pool_once, pool_lock_init);
    mtx_lock(&pool_mutex);
#endif

    ++obj->page->free_objects;

    switch (obj->page->max_size + sizeof(utl_StringPoolObjectBase)) {
        case sizeof(utl_StringPoolObjectSmall):
            obj->next = (utl_StringPoolObjectBase*)small_free_list;
            small_free_list = (utl_StringPoolObjectSmall*)obj;
            break;
        case sizeof(utl_StringPoolObjectMedium):
            obj->next = (utl_StringPoolObjectBase*)medium_free_list;
            medium_free_list = (utl_StringPoolObjectMedium*)obj;
            break;
        case sizeof(utl_StringPoolObjectBig):
            obj->next = (utl_StringPoolObjectBase*)big_free_list;
            big_free_list = (utl_StringPoolObjectBig*)obj;
            break;
        default:
            assert(0);
    }

#if UTL_STRING_POOL_MUTEX
    mtx_unlock(&pool_mutex);
#endif
}

utl_StringView utl_StringPool_realloc(utl_StringView string, size_t size) {
    if(string.data == NULL) {
        return utl_StringPool_alloc(size);
    }

    if(size > UTL_MAX_STRING_LENGTH) {
        return string;
    }

    const utl_StringPoolObjectBase* obj = (utl_StringPoolObjectBase*)string.data - 1;
    if(size + 1 > obj->page->max_size) {
        utl_StringView new_string = utl_StringPool_alloc(size);
        if(new_string.data == NULL)
            return string;
        memcpy(new_string.data, string.data, string.size);
        utl_StringPool_free(string);
        return new_string;
    }

    string.size = size;
    string.data[size] = '\0';
    return string;
}

#else

utl_StringView utl_StringPool_alloc(const size_t size) {
    if (size > UTL_MAX_STRING_LENGTH) {
        return (utl_StringView){
            .size = 0,
            .data = NULL,
        };
    }

    const utl_StringView ret = {
        .size = size,
        .data = malloc(size + 1),
    };

    ret.data[size] = '\0';
    return ret;
}

void utl_StringPool_free(const utl_StringView string) {
    free(string.data);
}

utl_StringView utl_StringPool_realloc(utl_StringView string, const size_t size) {
    if(string.data == NULL)
        return utl_StringPool_alloc(size);

    if(size > UTL_MAX_STRING_LENGTH)
        return string;

    string.data = realloc(string.data, size + 1);
    string.size = size;
    string.data[size] = '\0';
    return string;
}

#endif
