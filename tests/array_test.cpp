#include "array.hpp"

#include <gtest/gtest.h>
#include <initializer_list>
#include <string>
#include <type_traits>
#include <utility>

TEST(Array, InsertAndRemove) {
    Array<std::string> a(2);
    EXPECT_EQ(a.size(), 0);
    EXPECT_EQ(a.insert("a"), 0);
    EXPECT_EQ(a.insert("c"), 1);
    EXPECT_EQ(a.insert(1, a[0]), 1);
    ASSERT_EQ(a.size(), 3);
    EXPECT_EQ(a[1], "a");
    a[1] = "b";
    a.remove(0);
    ASSERT_EQ(a.size(), 2);
    EXPECT_EQ(a[0], "b");
    EXPECT_EQ(a[1], "c");
}

TEST(Array, CopyAndMove) {
    Array<int> a;
    a.insert(7);
    Array<int> copy(a);
    Array<int> assigned;
    assigned = a;
    ASSERT_EQ(copy.size(), 1);
    ASSERT_EQ(assigned.size(), 1);
    a[0] = 8;
    EXPECT_EQ(copy[0], 7);
    EXPECT_EQ(assigned[0], 7);

    int* address = &assigned[0];
    Array<int> moved(std::move(assigned));
    ASSERT_EQ(moved.size(), 1);
    EXPECT_EQ(&moved[0], address);
    copy = std::move(moved);
    ASSERT_EQ(copy.size(), 1);
    EXPECT_EQ(&copy[0], address);
    EXPECT_EQ(copy[0], 7);
}

template <typename A>
void checkTraversal(A& a) {
    auto forward = a.iterator();
    auto reverse = a.reverseIterator();
    for (int i = 0; i < a.size(); ++i) {
        ASSERT_TRUE(forward.hasNext());
        ASSERT_TRUE(reverse.hasNext());
        EXPECT_EQ(forward.get(), a[i]);
        EXPECT_EQ(reverse.get(), a[a.size() - 1 - i]);
        forward.next();
        reverse.next();
    }
    EXPECT_FALSE(forward.hasNext());
    EXPECT_FALSE(reverse.hasNext());
}

TEST(Array, TraversalInBothDirections) {
    for (int size : {0, 1, 3}) {
        Array<int> a;
        for (int i = 1; i <= size; ++i) {
            a.insert(i);
        }
        ASSERT_EQ(a.size(), size);
        checkTraversal(a);
        checkTraversal(std::as_const(a));
    }
}

TEST(Array, IteratorOperatorsAndRangeFor) {
    Array<int> a;
    a.insert(1);
    a.insert(2);
    auto it = a.iterator();
    it.set(3);
    EXPECT_EQ(*it++, 3);
    *it = 4;
    for (int& value : a) {
        value *= 2;
    }
    auto read = a.cbegin();
    static_assert(std::is_same_v<decltype(*read), const int&>);
    EXPECT_EQ(*read, 6);
    EXPECT_EQ(*++read, 8);
    EXPECT_TRUE(++read == a.cend());
}

struct Counted {
    inline static int alive = 0;
    Counted() { ++alive; }
    Counted(const Counted&) : Counted() {}
    Counted(Counted&&) = delete;
    ~Counted() { --alive; }
};

TEST(Array, ElementLifetime) {
    {
        Array<Counted> a(1);
        EXPECT_EQ(Counted::alive, 0);
        a.insert(Counted{});
        a.insert(Counted{});
        EXPECT_EQ(Counted::alive, 2);
        a.remove(0);
        EXPECT_EQ(Counted::alive, 1);
    }
    EXPECT_EQ(Counted::alive, 0);
}
