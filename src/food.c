/* food.c
 * 담당: 박지연
 * 설명: 식재료 등록·수정·삭제·수량 변경·검색 (F1, F5)
 */
#include <stdlib.h>
#include <string.h>
#include "food.h"

 /* 식재료 값이 올바른지 검사한다. 올바르면 1 */
static int isValidFood(const Food* item)
{
    if (item == NULL) return 0;
    if (item->name[0] == '\0') return 0;
    if (item->quantity <= 0) return 0;
    if (item->storage != FRIDGE && item->storage != FREEZER) return 0;
    return 1;
}

/* 냉장고를 capacity 4로 초기화한다. 할당 실패하면 items = NULL, capacity = 0 */
void initFridge(Fridge* f)
{
    if (f == NULL) return;
    f->count = 0;
    f->capacity = 4;
    f->items = (Food*)malloc(sizeof(Food) * f->capacity);
    if (f->items == NULL)
        f->capacity = 0;
}

/* 냉장고 메모리를 해제하고 비운다 */
void freeFridge(Fridge* f)
{
    if (f == NULL) return;
    free(f->items);
    f->items = NULL;
    f->count = 0;
    f->capacity = 0;
}

/* 식재료를 추가한다. 이름·유통기한·보관 방법이 같은 재료가 있으면 수량만 더한다 */
ResultCode addFood(Fridge* f, const Food* item)
{
    int i;

    if (f == NULL || !isValidFood(item))
        return RC_INVALID;

    for (i = 0; i < f->count; i++) {
        const Food* x = &f->items[i];
        if (strcmp(x->name, item->name) == 0 &&
            x->expire.year == item->expire.year &&
            x->expire.month == item->expire.month &&
            x->expire.day == item->expire.day &&
            x->storage == item->storage) {
            f->items[i].quantity += item->quantity;
            return RC_OK;
        }
    }

    if (f->count == f->capacity) {
        int newCap = (f->capacity == 0) ? 4 : f->capacity * 2;
        Food* tmp = (Food*)realloc(f->items, sizeof(Food) * newCap);
        if (tmp == NULL)
            return RC_NO_MEMORY;       /* 기존 데이터는 그대로 */
        f->items = tmp;
        f->capacity = newCap;
    }
    f->items[f->count++] = *item;
    return RC_OK;
}

/* idx번 재료를 item으로 덮어쓴다 */
ResultCode updateFood(Fridge* f, int idx, const Food* item)
{
    if (f == NULL) return RC_INVALID;
    if (idx < 0 || idx >= f->count) return RC_NOT_FOUND;
    if (!isValidFood(item)) return RC_INVALID;
    f->items[idx] = *item;
    return RC_OK;
}

/* idx번 재료를 삭제하고 뒤의 항목을 앞으로 당긴다 */
ResultCode removeFood(Fridge* f, int idx)
{
    if (f == NULL) return RC_INVALID;
    if (idx < 0 || idx >= f->count) return RC_NOT_FOUND;
    memmove(&f->items[idx], &f->items[idx + 1], sizeof(Food) * (f->count - idx - 1));
    f->count--;
    return RC_OK;
}

/* idx번 재료의 수량을 amount만큼 차감한다. 0이 되면 삭제한다 */
ResultCode useFood(Fridge* f, int idx, int amount)
{
    if (f == NULL) return RC_INVALID;
    if (idx < 0 || idx >= f->count) return RC_NOT_FOUND;
    if (amount <= 0) return RC_INVALID;
    if (amount > f->items[idx].quantity) return RC_NOT_ENOUGH;

    f->items[idx].quantity -= amount;
    if (f->items[idx].quantity == 0)
        return removeFood(f, idx);
    return RC_OK;
}

/* 이름이 같은 첫 번째 재료의 인덱스를 반환한다. 없으면 -1 */
int findFood(const Fridge* f, const char* name)
{
    int i;
    if (f == NULL || name == NULL) return -1;
    for (i = 0; i < f->count; i++)
        if (strcmp(f->items[i].name, name) == 0)
            return i;
    return -1;
}
