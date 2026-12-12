/* recipe.c
 * 담당: 최민솔
 * 설명: 요리 추천·재료 자동 차감·레시피 추가 (F3, F5)
 */
#include <stdlib.h>
#include <string.h>

#include "recipe.h"

/* TODO(최민솔): 구현 전 뼈대. 컴파일만 되는 빈 껍데기입니다. */

void initRecipeBook(RecipeBook *rb) { (void)rb; }
void freeRecipeBook(RecipeBook *rb) { (void)rb; }
ResultCode addRecipe(RecipeBook *rb, const Recipe *rc) { (void)rb; (void)rc; return RC_OK; }
int recommend(const Fridge *f, const RecipeBook *rb, Recommendation *out, int max) { (void)f; (void)rb; (void)out; (void)max; return 0; }
ResultCode cookRecipe(Fridge *f, const Recipe *rc) { (void)f; (void)rc; return RC_OK; }

/* recipe.c
 * 담당: 최민솔
 * 설명: 레시피 추가, 요리 추천(점수 계산), 요리 시 재료 자동 차감 (F3, F5)
 */
#include <stdlib.h>
#include <string.h>
#include "recipe.h"
#include "expiry.h"
#include "food.h"

 /* 레시피 책을 capacity 8로 초기화한다 */
void initRecipeBook(RecipeBook* rb)
{
    if (rb == NULL) return;
    rb->count = 0;
    rb->capacity = 8;
    rb->items = (Recipe*)malloc(sizeof(Recipe) * rb->capacity);
    if (rb->items == NULL)
        rb->capacity = 0;
}

/* 레시피 책 메모리를 해제한다 */
void freeRecipeBook(RecipeBook* rb)
{
    if (rb == NULL) return;
    free(rb->items);
    rb->items = NULL;
    rb->count = 0;
    rb->capacity = 0;
}

/* 레시피를 추가한다. 이름이 비었거나 재료가 잘못됐거나 이름이 중복이면 RC_INVALID */
ResultCode addRecipe(RecipeBook* rb, const Recipe* rc)
{
    int i;

    if (rb == NULL || rc == NULL) return RC_INVALID;
    if (rc->name[0] == '\0') return RC_INVALID;
    if (rc->ingCount < 1 || rc->ingCount > MAX_ING) return RC_INVALID;
    for (i = 0; i < rc->ingCount; i++)
        if (rc->amounts[i] <= 0 || rc->ingredients[i][0] == '\0')
            return RC_INVALID;
    for (i = 0; i < rb->count; i++)
        if (strcmp(rb->items[i].name, rc->name) == 0)
            return RC_INVALID;

    if (rb->count == rb->capacity) {
        int newCap = (rb->capacity == 0) ? 8 : rb->capacity * 2;
        Recipe* tmp = (Recipe*)realloc(rb->items, sizeof(Recipe) * newCap);
        if (tmp == NULL)
            return RC_NO_MEMORY;
        rb->items = tmp;
        rb->capacity = newCap;
    }
    rb->items[rb->count++] = *rc;
    return RC_OK;
}

/* 기한이 지나지 않은 같은 이름 재료의 수량 합계 */
static int countUsable(const Fridge* f, const char* name)
{
    int i, sum = 0;
    for (i = 0; i < f->count; i++)
        if (strcmp(f->items[i].name, name) == 0 && daysLeft(f->items[i].expire) >= 0)
            sum += f->items[i].quantity;
    return sum;
}

/* 해당 재료 중 임박(0 <= 남은일수 <= ALERT_DAYS)인 줄이 있으면 1 */
static int hasUrgent(const Fridge* f, const char* name)
{
    int i;
    for (i = 0; i < f->count; i++) {
        if (strcmp(f->items[i].name, name) == 0) {
            int d = daysLeft(f->items[i].expire);
            if (d >= 0 && d <= ALERT_DAYS)
                return 1;
        }
    }
    return 0;
}

static const RecipeBook* g_sortBook = NULL;   /* 정렬 비교 함수가 레시피 이름을 보기 위해 사용 */

/* qsort 비교 함수: 점수 내림차순 → 바로 가능한 것 → 레시피 이름 순 */
static int compareRecommend(const void* p, const void* q)
{
    const Recommendation* a = (const Recommendation*)p;
    const Recommendation* b = (const Recommendation*)q;

    if (a->score != b->score) return b->score - a->score;
    if (a->canCook != b->canCook) return b->canCook - a->canCook;
    return strcmp(g_sortBook->items[a->recipeIdx].name, g_sortBook->items[b->recipeIdx].name);
}

/* 보유 재료로 만들 수 있는 요리를 점수순으로 out에 채우고 개수를 반환한다 */
int recommend(const Fridge* f, const RecipeBook* rb, Recommendation* out, int max)
{
    int r, i, n = 0;

    if (f == NULL || rb == NULL || out == NULL || max <= 0) return 0;

    for (r = 0; r < rb->count && n < max; r++) {
        const Recipe* rc = &rb->items[r];
        Recommendation* o = &out[n];

        memset(o, 0, sizeof(*o));
        for (i = 0; i < rc->ingCount; i++) {
            if (countUsable(f, rc->ingredients[i]) >= rc->amounts[i]) {
                o->matched++;
                if (hasUrgent(f, rc->ingredients[i])) {
                    strcpy(o->urgent[o->urgentCount], rc->ingredients[i]);
                    o->urgentCount++;
                }
            }
            else {
                strcpy(o->missing[o->missingCount], rc->ingredients[i]);
                o->missingCount++;
            }
        }

        if (o->matched == 0 || o->matched * 2 < rc->ingCount)
            continue;

        o->recipeIdx = r;
        o->canCook = (o->matched == rc->ingCount);
        o->score = o->matched * 10 + o->urgentCount * 5 + (o->canCook ? 20 : 0);
        n++;
    }

    g_sortBook = rb;
    qsort(out, n, sizeof(Recommendation), compareRecommend);
    return n;
}

/* 기한 지나지 않은 같은 이름 줄 중 유통기한이 가장 빠른 줄의 인덱스. 없으면 -1 */
static int findEarliestUsable(const Fridge* f, const char* name)
{
    int i, best = -1;
    for (i = 0; i < f->count; i++) {
        if (strcmp(f->items[i].name, name) != 0 || daysLeft(f->items[i].expire) < 0)
            continue;
        if (best < 0 ||
            daysBetween(f->items[best].expire, f->items[i].expire) < 0)
            best = i;
    }
    return best;
}

/* 재료가 모두 충분할 때만 차감한다. 하나라도 부족하면 아무것도 차감하지 않는다 */
ResultCode cookRecipe(Fridge* f, const Recipe* rc)
{
    int i;

    if (f == NULL || rc == NULL) return RC_INVALID;

    for (i = 0; i < rc->ingCount; i++)
        if (countUsable(f, rc->ingredients[i]) < rc->amounts[i])
            return RC_NOT_ENOUGH;

    for (i = 0; i < rc->ingCount; i++) {
        int need = rc->amounts[i];
        while (need > 0) {
            int idx = findEarliestUsable(f, rc->ingredients[i]);   /* 삭제되면 인덱스가 밀리므로 매번 다시 찾는다 */
            int take;
            if (idx < 0) return RC_NOT_ENOUGH;
            take = f->items[idx].quantity < need ? f->items[idx].quantity : need;
            if (useFood(f, idx, take) != RC_OK) return RC_INVALID;
            need -= take;
        }
    }
    return RC_OK;
}
