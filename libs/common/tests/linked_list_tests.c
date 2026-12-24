
#include "common_tests.h"
#include "linked_list.h"
#include <CUnit/Basic.h>
#include <CUnit/CUnit.h>


typedef struct
{
    int num;
    lnode_t node;
} NumNode;

void verifyContents(llist_t *list, const int *numArray, int numArrayLen)
{
    lnode_t *node = nullptr;
    int count = 0;

    CU_ASSERT_EQUAL(list->size, numArrayLen);

    LLIST_FOR_EACH(list, node)
    {
        NumNode *num = LLIST_GET_ENTRY(node, NumNode);
        CU_ASSERT_PTR_NOT_NULL_FATAL(num);
        CU_ASSERT_EQUAL(num->num, numArray[count++]);
    }
}

void llistAddingElementsTest(void)
{
    llist_t list = {};
    llist_init(&list);

    const int LIST_SIZE = 10;

    NumNode nodes[LIST_SIZE];
    for (int i = 0; i < LIST_SIZE - 1; i++)
    {
        NumNode *n = &nodes[i];
        n->num = i;
        llist_init_node(&n->node, n);
        llist_append(&list, &n->node);
    }

    CU_ASSERT_EQUAL(list.size, LIST_SIZE - 1);

    lnode_t *n = llist_remove(&list, &nodes[LIST_SIZE - 1].node);
    CU_ASSERT_PTR_NULL(n); // This node wasn't added, so removal returns null

    lnode_t *node = nullptr;
    int count = 0;
    LLIST_FOR_EACH(&list, node)
    {
        NumNode *n = LLIST_GET_ENTRY(node, NumNode);
        CU_ASSERT_PTR_NOT_NULL_FATAL(n);
        CU_ASSERT_EQUAL(n->num, count++);
    }

    CU_ASSERT_EQUAL(count, LIST_SIZE - 1);

    n = llist_remove(&list, &nodes[3].node);
    CU_ASSERT_PTR_NOT_NULL(n);

    n = llist_remove(&list, &nodes[0].node);
    CU_ASSERT_PTR_NOT_NULL(n);

    int contents[LIST_SIZE];
    memset(contents, 0, sizeof(contents));
    count = 0;
    LLIST_FOR_EACH(&list, node)
    {
        NumNode *n = LLIST_GET_ENTRY(node, NumNode);
        CU_ASSERT_PTR_NOT_NULL_FATAL(n);
        contents[count++] = n->num;
    }

    int expected[] = {1, 2, 4, 5, 6, 7, 8, 0, 0, 0};
    for (int i = 0; i < LIST_SIZE; i++)
    {
        CU_ASSERT_EQUAL(contents[i], expected[i]);
    }
}

void llistPushPopTest(void)
{
    llist_t list = {};
    llist_init(&list);

    const int LIST_SIZE = 10;

    NumNode nodes[LIST_SIZE];
    for (int i = 0; i < LIST_SIZE; i++)
    {
        NumNode *n = &nodes[i];
        n->num = i;
        llist_init_node(&n->node, n);
    }

    llist_push_back(&list, &nodes[1].node);
    CU_ASSERT_EQUAL(list.size, 1);
    llist_push_front(&list, &nodes[4].node);
    CU_ASSERT_EQUAL(list.size, 2);
    llist_push_back(&list, &nodes[2].node);
    CU_ASSERT_EQUAL(list.size, 3);
    llist_push_back(&list, &nodes[8].node);
    CU_ASSERT_EQUAL(list.size, 4);
    llist_push_front(&list, &nodes[3].node);
    CU_ASSERT_EQUAL(list.size, 5);

    int expected1[] = {3, 4, 1, 2, 8};
    verifyContents(&list, expected1, 5);

    lnode_t *n = nullptr;
    n = llist_pop_back(&list);
    CU_ASSERT_PTR_NOT_NULL(n)
    CU_ASSERT_EQUAL(n, &nodes[8].node);

    n = llist_pop_back(&list);
    CU_ASSERT_PTR_NOT_NULL(n)
    CU_ASSERT_EQUAL(n, &nodes[2].node);

    n = llist_pop_front(&list);
    CU_ASSERT_PTR_NOT_NULL(n)
    CU_ASSERT_EQUAL(n, &nodes[3].node);

    int expected2[] = {4, 1};
    verifyContents(&list, expected2, 2);

    n = llist_pop_front(&list);
    CU_ASSERT_PTR_NOT_NULL(n)
    CU_ASSERT_EQUAL(n, &nodes[4].node);

    n = llist_pop_front(&list);
    CU_ASSERT_PTR_NOT_NULL(n)
    CU_ASSERT_EQUAL(n, &nodes[1].node);

    CU_ASSERT_EQUAL(list.size, 0);

    n = llist_pop_front(&list);
    CU_ASSERT_PTR_NULL(n)

    CU_ASSERT_EQUAL(list.size, 0);
}

void llistPopFrontTillEmpty()
{
    llist_t list = {};
    llist_init(&list);

    const int LIST_SIZE = 5;

    NumNode nodes[LIST_SIZE];
    for (int i = 0; i < LIST_SIZE; i++)
    {
        NumNode *n = &nodes[i];
        n->num = i;
        llist_init_node(&n->node, n);
        llist_append(&list, &n->node);
    }

    lnode_t *n = nullptr;
    for (int i = 0; i < LIST_SIZE; i++)
    {
        n = llist_pop_front(&list);
        CU_ASSERT_PTR_NOT_NULL(n)
        CU_ASSERT_EQUAL(n, &nodes[i].node);
        CU_ASSERT_EQUAL(list.size, LIST_SIZE - i - 1);
    }

    n = llist_pop_front(&list);
    CU_ASSERT_PTR_NULL(n)
    CU_ASSERT_EQUAL(list.size, 0);

    n = llist_pop_front(&list);
    CU_ASSERT_PTR_NULL(n)
    CU_ASSERT_EQUAL(list.size, 0);

    n = llist_pop_front(&list);
    CU_ASSERT_PTR_NULL(n)
    CU_ASSERT_EQUAL(list.size, 0);

    n = llist_pop_front(&list);
    CU_ASSERT_PTR_NULL(n)
    CU_ASSERT_EQUAL(list.size, 0);
}

void llistPopBackTillEmpty()
{
    llist_t list = {};
    llist_init(&list);

    const int LIST_SIZE = 5;

    NumNode nodes[LIST_SIZE];
    for (int i = 0; i < LIST_SIZE; i++)
    {
        NumNode *n = &nodes[i];
        n->num = i;
        llist_init_node(&n->node, n);
        llist_append(&list, &n->node);
    }

    lnode_t *n = nullptr;
    for (int i = 0; i < LIST_SIZE; i++)
    {
        n = llist_pop_back(&list);
        CU_ASSERT_PTR_NOT_NULL(n)
        CU_ASSERT_EQUAL(n, &nodes[LIST_SIZE - i - 1].node);
        CU_ASSERT_EQUAL(list.size, LIST_SIZE - i - 1);
    }

    n = llist_pop_back(&list);
    CU_ASSERT_PTR_NULL(n)
    CU_ASSERT_EQUAL(list.size, 0);

    n = llist_pop_back(&list);
    CU_ASSERT_PTR_NULL(n)
    CU_ASSERT_EQUAL(list.size, 0);
}

void llistTransferBetweeenQueues()
{
    llist_t inList = {};
    llist_init(&inList);
    llist_t outList = {};
    llist_init(&outList);

    const int LIST_SIZE = 2;

    NumNode nodes[LIST_SIZE];
    for (int i = 0; i < LIST_SIZE; i++)
    {
        NumNode *n = &nodes[i];
        n->num = i;
        llist_init_node(&n->node, n);
        llist_append(&inList, &n->node);
    }

    CU_ASSERT_EQUAL(inList.size, 2);
    lnode_t *n0 = llist_pop_front(&inList);
    CU_ASSERT_PTR_NOT_NULL(n0);
    CU_ASSERT_EQUAL(inList.size, 1);
    CU_ASSERT_PTR_NULL(n0->next);
    CU_ASSERT_PTR_NULL(n0->prev);


    CU_ASSERT_EQUAL(inList.size, 1);
    lnode_t *n1 = llist_pop_front(&inList);
    CU_ASSERT_PTR_NOT_NULL(n1);
    CU_ASSERT_EQUAL(inList.size, 0);
    CU_ASSERT_PTR_NULL(n1->next);
    CU_ASSERT_PTR_NULL(n1->prev);

    CU_ASSERT_EQUAL(outList.size, 0);
    llist_append(&outList, n0);
    CU_ASSERT_EQUAL(outList.size, 1);

    lnode_t *lnode = nullptr;
    int inListCount = 0;
    int inListSize = (int) inList.size;
    int outListCount = 0;
    int outListSize = (int) outList.size;

    while ((lnode = llist_pop_front(&inList)) != nullptr)
    {
        inListCount++;
    }

    while ((lnode = llist_pop_front(&outList)) != nullptr)
    {
        outListCount++;
    }

    CU_ASSERT_EQUAL(inListCount, inListSize);
    CU_ASSERT_EQUAL(outListCount, outListSize);
}

void registerLinkedListTests(void)
{
    CU_pSuite suite = CU_add_suite("Linked List Tests", nullptr, nullptr);
    CU_add_test(suite, "Adding/Removing Elements", llistAddingElementsTest);
    CU_add_test(suite, "Push/Pop Elements", llistPushPopTest);
    CU_add_test(suite, "Pop Till Front Empty", llistPopFrontTillEmpty);
    CU_add_test(suite, "Pop Till Back Empty", llistPopBackTillEmpty);
    CU_add_test(suite, "Transfer Between Queues", llistTransferBetweeenQueues);
}
