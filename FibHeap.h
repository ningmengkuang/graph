// // O2 optimization
// #pragma GCC optimize("O2")
#ifndef FIB_HEAP_H
#define FIB_HEAP_H

#include <assert.h>
#include <climits>
#include <stdio.h>
#include <vector>
#include <algorithm>
#include <random>
#include <stdint.h>

#define IS_NULL(p) (!(p))
#define NOT_NULL(p) ((p))
#define NULL_ADDR 0

template <typename T>
class FibHeap
{
public:
    // 节点地址即 std::vector 下标；0 保留为 NIL，故合法下标从 1 开始
    typedef uint32_t AddrType;
private:
    struct FibNode
    {
        AddrType par, child;
        AddrType left, right /*x与其兄弟节点被链接成了一个环形链表*/;
        // 该节点孩子链表的节点数目
        AddrType degree : 31;
        // 该节点自从上一次成为另一个节点的孩子后,是否失去过孩子.
        AddrType mark : 1;
        T data;
        FibNode(T key,AddrType this_addr)
        {
            mark = 0;
            degree = 0;
            data = key;
            this->left = this->right = this_addr;
            this->par = 0;
            this->child = 0;
        }
    };
    std::vector<FibNode> h;
    /* consolidate 的桶:度数为 D 的节点至少有 F_{D+2} 个后代,故 D < log_phi(2^bits);
       log_phi(2^bits) = 1.4404*bits < 3*bits/2,定长数组必然够用,不必每次分配/扩容。
       写成由 AddrType 宽度导出的式子,换宽地址时不用再手改这个魔数 */
    static constexpr size_t MAX_DEGREE = sizeof(AddrType) * CHAR_BIT * 3 / 2;
    AddrType tree_list[MAX_DEGREE] = {};
    AddrType min_node;
    AddrType _size;
    /*将h1,h2所在根链表合并,并返回最小节点(默认h1,h2是原堆中最小节点)*/
    AddrType merge_root_list(AddrType h1, AddrType h2)
    {
        if (IS_NULL(h1))
            return h2;
        if (IS_NULL(h2))
            return h1;
        AddrType r1 = h[h1].right;
        AddrType r2 = h[h2].right;
        h[r1].left = h2;
        h[r2].left = h1;
        h[h1].right = r2;
        h[h2].right = r1;
        if (h[h1].data < h[h2].data)
            return h1;
        else
            return h2;
    }
    /*把一个环链表直接接到 h1 之后（不比较键值），返回环上任一头节点*/
    AddrType concat(AddrType h1, AddrType h2)
    {
        if (IS_NULL(h1))
            return h2;
        if (IS_NULL(h2))
            return h1;
        AddrType r1 = h[h1].right;
        AddrType r2 = h[h2].right;
        h[r1].left = h2;
        h[r2].left = h1;
        h[h1].right = r2;
        h[h2].right = r1;
        return h1;
    }
    /*将h1,h2合并为一个树*/
    AddrType merge_as_subtree(AddrType h1, AddrType h2)
    {
        if (h[h1].data > h[h2].data)
            std::swap(h1, h2);
        h[h1].child = concat(h[h1].child, h2); // 孩子链表谁是头无所谓，省掉一次键值比较
        h[h2].par = h1;
        h[h1].degree++;
        h[h2].mark = 0;
        return h1;
    }
    //级联剪切
    void cascading_cut(AddrType y)
    {
        AddrType p = h[y].par;
        while (NOT_NULL(p))
        {
            if (h[p].mark)
            {
                cut(y);
                y = p;
                p = h[p].par;
            }
            else
            {
                h[p].mark = true;
                cut(y);
                break;
            }
        }
    }
    void cut(AddrType x)
    {
        if (x == h[h[x].par].child)
        {
            if (h[x].right == x)
                h[h[x].par].child = NULL_ADDR;
            else
                h[h[x].par].child = h[x].right;
        }
        h[h[x].par].degree--;
        h[h[x].right].left = h[x].left;
        h[h[x].left].right = h[x].right;
        h[x].left = h[x].right = x;
        h[x].par = NULL_ADDR;
        h[x].mark = 0;
        min_node = merge_root_list(min_node, x);
    }
    
    void consolidate();
public:
    FibHeap(AddrType reserve_size)
    {
        h.reserve(reserve_size);
        h.push_back(FibNode(T(), NULL_ADDR)); // h[0] 为哨兵，避免真实节点占用地址 0
        min_node = NULL_ADDR;
        _size = 0;
    }
    ~FibHeap(){h.clear();}
    /* 堆中当前的元素个数（懒删除掉的节点不计入） */
    AddrType size() const { return _size; }
    bool empty() const { return _size == 0; }
    AddrType insert(T key);
    T extract_min();
    void decrease_key(AddrType x, T key)
    {
        if(h[x].data <= key)
            return;
        h[x].data = key;
        if (NOT_NULL(h[x].par) && key < h[h[x].par].data)
        {
            cascading_cut(x);
        }
        if (key < h[min_node].data)
            min_node = x;
    }
    void print_list(AddrType head)
    {
        if (IS_NULL(head))
            return;
        AddrType p = head;
        do
        {
            printf("%d", h[p].data);
            p = h[p].right;
            if (p != head)
                printf(",");
        } while (p != head);
    }
    void print_root_list()
    {
        printf("Root list:");
        print_list(min_node);
        printf("\n");
    }
};
template <typename T>
typename FibHeap<T>::AddrType FibHeap<T>::insert(T key)
{
    AddrType new_node = h.size();
    h.push_back(FibNode(key,new_node));
    _size++;
    if (IS_NULL(min_node))
    {
        min_node = new_node;
    }
    else
    {
        h[new_node].right = h[min_node].right;
        h[new_node].left = min_node;
        h[min_node].right = new_node;
        h[h[new_node].right].left = new_node;
        if (key < h[min_node].data)
            min_node = new_node;
    }
    return new_node;
}
template <typename T>
T FibHeap<T>::extract_min()
{
    if (NOT_NULL(min_node))
    {
        T ans = h[min_node].data;
        _size--;
        if (_size == 0) // 如果堆中没有节点了
        {
            // delete min_node;
            min_node = 0;
        }
        else // 堆中还剩下节点
        {
            AddrType new_min = 0;
            if (h[min_node].right != min_node) // 如果根链表中有不止一个节点
            {
                new_min = h[min_node].right;
                // 将min_node从根链表中移除
                h[h[min_node].right].left = h[min_node].left;
                h[h[min_node].left].right = h[min_node].right;
            }
            // 将min_node所有的子节点放到根链表中
            AddrType child_list_head = h[min_node].child;
            if (child_list_head) // 如果min_node子节点链表非空
            {
                AddrType p = child_list_head;
                do
                {
                    AddrType succ = h[p].right;
                    h[p].par = NULL_ADDR;
                    p = succ;
                } while (p != child_list_head);
                new_min = merge_root_list(new_min, child_list_head);
            }
            // 此时new_min是新的堆的最小节点
            // delete min_node; 
            min_node = new_min;
            consolidate();
        }
        return ans;
    }
    return T();
}
template <typename T>
void FibHeap<T>::consolidate()
{
    if (h[min_node].right == min_node)
        return;
    AddrType p = min_node;
    AddrType maxD = 0;
    do
    {
        AddrType succ = h[p].right;
        h[p].right = h[p].left = p;
        AddrType d = h[p].degree;
        while (NOT_NULL(tree_list[d]))
        {
            p = merge_as_subtree(p, tree_list[d]);
            tree_list[d] = NULL_ADDR;
            d++;
            assert(d < MAX_DEGREE);
        }
        tree_list[d] = p;
        if (d > maxD)
            maxD = d;
        p = succ;
    } while (p != min_node);
    // 重建根链表：桶里都是已隔离成单点的树根，直接串成环，顺带求出新的最小值
    AddrType head = NULL_ADDR, tail = NULL_ADDR, best = NULL_ADDR;
    for (AddrType i = 0; i <= maxD; ++i)
    {
        AddrType cur = tree_list[i];
        if (IS_NULL(cur))
            continue;
        tree_list[i] = NULL_ADDR; // 边用边清，数组下次直接可用
        if (IS_NULL(head))
            head = tail = cur;
        else
        {
            h[cur].left = tail;
            h[cur].right = head;
            h[tail].right = cur;
            h[head].left = cur;
            tail = cur;
        }
        if (IS_NULL(best) || h[cur].data < h[best].data)
            best = cur;
    }
    min_node = best;
}

#endif