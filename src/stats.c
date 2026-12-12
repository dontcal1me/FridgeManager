/* stats.c
 * 담당: 박지연
 * 설명: 폐기 기록 추가, 기한 지난 재료 일괄 폐기, 통계 계산 (F6)
 */
#include <stdlib.h>
#include <string.h>
#include "stats.h"
#include "expiry.h"
#include "food.h"

 /* 폐기 기록을 capacity 4로 초기화한다 */
void initWasteList(WasteList* w)
{
    if (w == NULL) return;
    w->count = 0;
    w->capacity = 4;
    w->items = (WasteRecord*)malloc(sizeof(WasteRecord) * w->capacity);
    if (w->items == NULL)
        w->capacity = 0;
}

/* 폐기 기록 메모리를 해제한다 */
void freeWasteList(WasteList* w)
{
    if (w == NULL) return;
    free(w->items);
    w->items = NULL;
    w->count = 0;
    w->capacity = 0;
}

/* 기록을 그대로 배열 끝에 추가한다 (파일 불러오기용) */
ResultCode appendWaste(WasteList* w, const WasteRecord* rec)
{
    if (w == NULL || rec == NULL) return RC_INVALID;

    if (w->count == w->capacity) {
        int newCap = (w->capacity == 0) ? 4 : w->capacity * 2;
        WasteRecord* tmp = (WasteRecord*)realloc(w->items, sizeof(WasteRecord) * newCap);
        if (tmp == NULL)
            return RC_NO_MEMORY;
        w->items = tmp;
        w->capacity = newCap;
    }
    w->items[w->count++] = *rec;
    return RC_OK;
}

/* 재료를 폐기 기록으로 추가한다 (폐기일 = today) */
ResultCode addWaste(WasteList* w, const Food* item, Date today)
{
    WasteRecord rec;

    if (w == NULL || item == NULL) return RC_INVALID;
    memset(&rec, 0, sizeof(rec));
    strncpy(rec.name, item->name, NAME_LEN - 1);
    rec.quantity = item->quantity;
    rec.storage = item->storage;
    rec.expire = item->expire;
    rec.discarded = today;
    return appendWaste(w, &rec);
}

/* 기한 지난 재료를 뒤에서부터 훑으며 폐기한다. 폐기한 개수를 반환 */
int discardExpired(Fridge* f, WasteList* w)
{
    int i, n = 0;
    Date today;

    if (f == NULL || w == NULL) return 0;
    today = getToday();
    for (i = f->count - 1; i >= 0; i--) {
        if (daysLeft(f->items[i].expire) < 0) {
            if (addWaste(w, &f->items[i], today) != RC_OK)
                continue;                      /* 기록 실패 시 재료는 남겨 둔다 */
            removeFood(f, i);
            n++;
        }
    }
    return n;
}

/* 폐기 기록으로 통계를 계산한다 */
void computeWasteStats(const WasteList* w, Date today, WasteStats* out)
{
    int i, j;

    if (out == NULL) return;
    memset(out, 0, sizeof(*out));
    if (w == NULL) return;

    out->totalRecords = w->count;
    for (i = 0; i < w->count; i++) {
        const WasteRecord* r = &w->items[i];
        int same = 0;

        out->totalQuantity += r->quantity;
        if (r->storage == FREEZER) out->freezerCount++;
        else                       out->fridgeCount++;
        if (r->discarded.year == today.year && r->discarded.month == today.month)
            out->thisMonth++;

        for (j = 0; j < w->count; j++)
            if (strcmp(w->items[j].name, r->name) == 0)
                same++;
        if (same > out->topCount) {            /* 같으면 먼저 나온 재료 유지 */
            out->topCount = same;
            strncpy(out->topName, r->name, NAME_LEN - 1);
        }
    }
}
