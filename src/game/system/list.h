#ifndef LIST_H
#define LIST_H

// A list of anything, with iterators. Each item is copied into a node of its own.

template <class ITEM>
struct ListNode {
    ITEM item;
    ListNode *previous;
    ListNode *next;

    ListNode(const ITEM &item = ITEM(), ListNode *previous = 0, ListNode *next = 0) : item(item), previous(previous), next(next) {}
};

template <class ITEM>
struct List;

// Goes through a list that it can't change.
template <class ITEM>
struct mmlConstListItr {
    ListNode<ITEM> *first; // the empty one of the list
    ListNode<ITEM> *node; // where it is

    mmlConstListItr();
    mmlConstListItr(const List<ITEM> &list, ListNode<ITEM> *node);
    virtual ~mmlConstListItr();
    virtual const ITEM &operator*() const;
    mmlConstListItr &operator++();
    int operator==(const mmlConstListItr &other) const;
    int operator!=(const mmlConstListItr &other) const;
};

// The same for a list that it can change.
template <class ITEM>
struct mmlListItr : mmlConstListItr<ITEM> {
    mmlListItr();
    mmlListItr(const List<ITEM> &list, ListNode<ITEM> *node);
    virtual const ITEM &operator*() const;
    ITEM &operator*();
    mmlListItr &operator++();
    mmlListItr &operator--();
    mmlListItr operator++(int);
};

// A list with an empty node at each end, so that a node always has one before and one behind it.
template <class ITEM>
struct List {
    int count;
    ListNode<ITEM> *first; // these two: the empty ones
    ListNode<ITEM> *last;

    List();
    List(const List &other);
    ~List(); // empties it and frees both empty nodes
    List &operator=(const List &other);
    void RS_create(); // makes the two empty nodes
    unsigned int RS_getCount() const;
    int RS_isEmpty() const;
    ITEM &RS_getFirst();
    ITEM &RS_getLast();
    mmlListItr<ITEM> RS_begin(); // the first item; RS_end is behind the last one
    mmlListItr<ITEM> RS_end();
    mmlConstListItr<ITEM> RS_begin() const;
    mmlConstListItr<ITEM> RS_end() const;
    mmlListItr<ITEM> RS_insertBefore(mmlListItr<ITEM> place, const ITEM &item); // returns the new one's place
    void RS_addLast(const ITEM &item);
    mmlListItr<ITEM> RS_removeAt(mmlListItr<ITEM> place); // returns the place after it
    mmlListItr<ITEM> RS_removeFrom(mmlListItr<ITEM> place, mmlListItr<ITEM> end); // up to the one before end; returns end
    void RS_removeFirst();
    void RS_removeLast();
    void RS_remove(const ITEM &item); // the first one that is the same
    void RS_removeAll(const ITEM &item); // every one that is the same
    void RS_clear();
};

template <class ITEM>
mmlConstListItr<ITEM>::mmlConstListItr()
{
    first = 0;
    node = 0;
}

template <class ITEM>
mmlConstListItr<ITEM>::mmlConstListItr(const List<ITEM> &list, ListNode<ITEM> *node)
{
    first = list.first;
    this->node = node;
}

template <class ITEM>
mmlConstListItr<ITEM>::~mmlConstListItr()
{
}

template <class ITEM>
const ITEM &mmlConstListItr<ITEM>::operator*() const
{
    return node->item;
}

template <class ITEM>
mmlConstListItr<ITEM> &mmlConstListItr<ITEM>::operator++()
{
    // UNUSED: the test does nothing, so there has to be a node.
    if (!node)
        ;
    node = node->next;
    return *this;
}

template <class ITEM>
int mmlConstListItr<ITEM>::operator==(const mmlConstListItr<ITEM> &other) const
{
    return node == other.node;
}

template <class ITEM>
int mmlConstListItr<ITEM>::operator!=(const mmlConstListItr<ITEM> &other) const
{
    return !(*this == other);
}

template <class ITEM>
mmlListItr<ITEM>::mmlListItr()
{
}

template <class ITEM>
mmlListItr<ITEM>::mmlListItr(const List<ITEM> &list, ListNode<ITEM> *node) : mmlConstListItr<ITEM>(list, node)
{
}

template <class ITEM>
const ITEM &mmlListItr<ITEM>::operator*() const
{
    return node->item;
}

template <class ITEM>
ITEM &mmlListItr<ITEM>::operator*()
{
    return node->item;
}

template <class ITEM>
mmlListItr<ITEM> &mmlListItr<ITEM>::operator++()
{
    if (!node)
        ;
    node = node->next;
    return *this;
}

template <class ITEM>
mmlListItr<ITEM> &mmlListItr<ITEM>::operator--()
{
    node = node->previous;
    return *this;
}

template <class ITEM>
mmlListItr<ITEM> mmlListItr<ITEM>::operator++(int)
{
    mmlListItr<ITEM> old = *this;

    ++*this;
    return old;
}

template <class ITEM>
List<ITEM>::List()
{
    RS_create();
}

template <class ITEM>
List<ITEM>::List(const List<ITEM> &other)
{
    RS_create();
    *this = other;
}

template <class ITEM>
List<ITEM>::~List()
{
    while (count)
        RS_removeFirst();
    delete first;
    delete last;
}

// What was in it before goes away.
template <class ITEM>
List<ITEM> &List<ITEM>::operator=(const List<ITEM> &other)
{
    if (this == &other)
        return *this;
    while (count)
        RS_removeFirst();
    for (mmlConstListItr<ITEM> place = other.RS_begin(); place != other.RS_end(); ++place)
        RS_addLast(*place);
    return *this;
}

template <class ITEM>
void List<ITEM>::RS_create()
{
    count = 0;
    first = new ListNode<ITEM>;
    last = new ListNode<ITEM>;
    first->next = last;
    last->previous = first;
}

template <class ITEM>
unsigned int List<ITEM>::RS_getCount() const
{
    return count;
}

template <class ITEM>
int List<ITEM>::RS_isEmpty() const
{
    return count == 0;
}

template <class ITEM>
ITEM &List<ITEM>::RS_getFirst()
{
    mmlListItr<ITEM> place = RS_begin();

    return *place;
}

template <class ITEM>
ITEM &List<ITEM>::RS_getLast()
{
    mmlListItr<ITEM> place = RS_end();

    --place;
    return *place;
}

template <class ITEM>
mmlListItr<ITEM> List<ITEM>::RS_begin()
{
    mmlListItr<ITEM> place(*this, first);

    return ++place;
}

template <class ITEM>
mmlListItr<ITEM> List<ITEM>::RS_end()
{
    return mmlListItr<ITEM>(*this, last);
}

template <class ITEM>
mmlConstListItr<ITEM> List<ITEM>::RS_begin() const
{
    mmlConstListItr<ITEM> place(*this, first);

    return ++place;
}

template <class ITEM>
mmlConstListItr<ITEM> List<ITEM>::RS_end() const
{
    return mmlConstListItr<ITEM>(*this, last);
}

template <class ITEM>
mmlListItr<ITEM> List<ITEM>::RS_insertBefore(mmlListItr<ITEM> place, const ITEM &item)
{
    ListNode<ITEM> *node = place.node;

    node->previous->next = new ListNode<ITEM>(item, node->previous, node);
    node->previous = node->previous->next;
    count++;
    return mmlListItr<ITEM>(*this, node->previous);
}

template <class ITEM>
void List<ITEM>::RS_addLast(const ITEM &item)
{
    RS_insertBefore(RS_end(), item);
}

template <class ITEM>
mmlListItr<ITEM> List<ITEM>::RS_removeAt(mmlListItr<ITEM> place)
{
    ListNode<ITEM> *node = place.node;
    mmlListItr<ITEM> after(*this, node->next);

    node->previous->next = node->next;
    node->next->previous = node->previous;
    delete node;
    count--;
    return after;
}

template <class ITEM>
mmlListItr<ITEM> List<ITEM>::RS_removeFrom(mmlListItr<ITEM> place, mmlListItr<ITEM> end)
{
    for (mmlListItr<ITEM> next = place; next != end;)
        next = RS_removeAt(next);
    return end;
}

template <class ITEM>
void List<ITEM>::RS_removeFirst()
{
    RS_removeAt(RS_begin());
}

template <class ITEM>
void List<ITEM>::RS_removeLast()
{
    RS_removeAt(--RS_end());
}

template <class ITEM>
void List<ITEM>::RS_remove(const ITEM &item)
{
    for (mmlListItr<ITEM> place = RS_begin(); place != RS_end(); ++place) {
        if (*place == item) {
            RS_removeAt(place);
            break;
        }
    }
}

template <class ITEM>
void List<ITEM>::RS_removeAll(const ITEM &item)
{
    mmlListItr<ITEM> place = RS_begin();

    while (place != RS_end()) {
        if (*place == item)
            RS_removeAt(place++);
        else
            ++place;
    }
}

template <class ITEM>
void List<ITEM>::RS_clear()
{
    RS_removeFrom(RS_begin(), RS_end());
}

#endif
