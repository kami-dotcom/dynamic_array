#include "array.h"

#include <string>
#include <utility>

#include "gtest/gtest.h"

static std::string LongString(int i) {
  return "a string long enough to be stored on the heap #" +
         std::to_string(i);
}

static std::string ToString(int value) { return std::to_string(value); }
static std::string ToString(const std::string& value) { return value; }

template <typename T>
static std::string Join(const Array<T>& a) {
  std::string result;
  for (int i = 0; i < a.size(); ++i) {
    if (i > 0) {
      result += ' ';
    }
    result += ToString(a[i]);
  }
  return result;
}

struct Tracked {
  explicit Tracked(int v) : value(v) { ++alive; }
  Tracked(const Tracked& other) : value(other.value) {
    ++copies;
    ++alive;
  }
  Tracked(Tracked&& other) noexcept : value(other.value) {
    ++moves;
    ++alive;
  }
  ~Tracked() { --alive; }

  static inline int copies = 0;
  static inline int moves = 0;
  static inline int alive = 0;

  int value;
};

TEST(Growth, FullArrayMovesStrings) {
  Array<std::string> a(4);
  for (int i = 0; i < 4; ++i) {
    a.insert(LongString(i));
  }
  ASSERT_EQ(a.size(), a.capacity());

  a.insert(LongString(4));

  EXPECT_GT(a.capacity(), 4);
  ASSERT_EQ(a.size(), 5);
  for (int i = 0; i < 5; ++i) {
    EXPECT_EQ(a[i], LongString(i));
  }
}

TEST(Insert, IntsAtBeginningMiddleEnd) {
  Array<int> a;
  EXPECT_EQ(a.insert(3), 0);
  EXPECT_EQ(a.insert(0, 1), 0);
  EXPECT_EQ(a.insert(1, 2), 1);
  EXPECT_EQ(a.insert(a.size(), 4), 3);
  EXPECT_EQ(Join(a), "1 2 3 4");
}

TEST(Insert, StringsAtBeginningMiddleEnd) {
  Array<std::string> a;
  a.insert("c");
  a.insert(0, "a");
  a.insert(1, "b");
  a.insert(a.size(), "d");
  EXPECT_EQ(Join(a), "a b c d");
}

TEST(Insert, ElementOfSameArray) {
  Array<std::string> a(3);
  a.insert(LongString(0));
  a.insert(LongString(1));
  a.insert(LongString(2));
  ASSERT_EQ(a.size(), a.capacity());

  a.insert(0, a[2]);

  ASSERT_EQ(a.size(), 4);
  EXPECT_EQ(a[0], LongString(2));
  EXPECT_EQ(a[1], LongString(0));
  EXPECT_EQ(a[2], LongString(1));
  EXPECT_EQ(a[3], LongString(2));
}

TEST(Remove, IntsFromBeginningMiddleEnd) {
  Array<int> a;
  for (int i = 1; i <= 5; ++i) {
    a.insert(i);
  }
  const int capacity = a.capacity();

  a.remove(0);
  a.remove(1);
  a.remove(a.size() - 1);

  EXPECT_EQ(Join(a), "2 4");
  EXPECT_EQ(a.capacity(), capacity);
}

TEST(Remove, StringsFromBeginningMiddleEnd) {
  Array<std::string> a;
  for (int i = 0; i < 5; ++i) {
    a.insert(LongString(i));
  }
  const int capacity = a.capacity();

  a.remove(0);
  a.remove(1);
  a.remove(a.size() - 1);

  ASSERT_EQ(a.size(), 2);
  EXPECT_EQ(a[0], LongString(1));
  EXPECT_EQ(a[1], LongString(3));
  EXPECT_EQ(a.capacity(), capacity);
}

TEST(CopyMove, DeepCopy) {
  Array<std::string> a;
  for (int i = 0; i < 3; ++i) {
    a.insert(LongString(i));
  }

  Array<std::string> b(a);

  EXPECT_NE(&b[0], &a[0]);
  EXPECT_EQ(Join(b), Join(a));
  b[0] = "changed";
  EXPECT_EQ(a[0], LongString(0));
}

TEST(CopyMove, CopyAssignment) {
  Array<std::string> a;
  a.insert("x");
  a.insert("y");
  Array<std::string> b;
  b.insert("old");

  b = a;

  EXPECT_EQ(Join(b), "x y");
  b[0] = "changed";
  EXPECT_EQ(Join(a), "x y");
}

TEST(CopyMove, SelfAssignment) {
  Array<std::string> a;
  a.insert(LongString(0));
  a.insert(LongString(1));
  Array<std::string>& same = a;

  a = same;

  ASSERT_EQ(a.size(), 2);
  EXPECT_EQ(a[0], LongString(0));
  EXPECT_EQ(a[1], LongString(1));
}

TEST(CopyMove, MoveConstructorTakesBuffer) {
  Array<std::string> a;
  for (int i = 0; i < 3; ++i) {
    a.insert(LongString(i));
  }
  const std::string* buffer = &a[0];

  Array<std::string> b(std::move(a));

  EXPECT_EQ(&b[0], buffer);
  EXPECT_EQ(b.size(), 3);
  EXPECT_EQ(a.size(), 0);

  a.insert("reused");
  EXPECT_EQ(Join(a), "reused");
}

TEST(CopyMove, MoveAssignment) {
  Array<std::string> a;
  for (int i = 0; i < 3; ++i) {
    a.insert(LongString(i));
  }
  const std::string* buffer = &a[0];
  Array<std::string> b;
  b.insert("old");

  b = std::move(a);

  EXPECT_EQ(&b[0], buffer);
  EXPECT_EQ(b.size(), 3);
  EXPECT_EQ(a.size(), 0);
}

TEST(Iterators, PdfExample) {
  Array<int> a;
  for (int i = 0; i < 10; ++i) {
    a.insert(i + 1);
  }
  for (int i = 0; i < a.size(); ++i) {
    a[i] *= 2;
  }

  std::string visited;
  for (auto it = a.iterator(); it.hasNext(); it.next()) {
    visited += std::to_string(it.get()) + " ";
  }

  EXPECT_EQ(visited, "2 4 6 8 10 12 14 16 18 20 ");
}

TEST(Iterators, ReverseAndSet) {
  Array<int> a;
  for (int i = 1; i <= 5; ++i) {
    a.insert(i);
  }

  std::string visited;
  for (auto it = a.reverseIterator(); it.hasNext(); it.next()) {
    visited += std::to_string(it.get());
    it.set(it.get() * 10);
  }

  EXPECT_EQ(visited, "54321");
  EXPECT_EQ(Join(a), "10 20 30 40 50");
}

TEST(Lifetime, GrowMovesInsteadOfCopying) {
  Array<Tracked> a(4);
  for (int i = 0; i < 4; ++i) {
    a.insert(Tracked(i));
  }
  const int copies_before = Tracked::copies;
  const int moves_before = Tracked::moves;

  a.insert(Tracked(4));

  EXPECT_EQ(Tracked::copies - copies_before, 1);
  EXPECT_EQ(Tracked::moves - moves_before, 5);
}

TEST(Lifetime, RemoveAndDestructorDestroyElements) {
  const int alive_before = Tracked::alive;
  {
    Array<Tracked> a;
    for (int i = 0; i < 5; ++i) {
      a.insert(Tracked(i));
    }
    EXPECT_EQ(Tracked::alive - alive_before, 5);

    a.remove(2);

    EXPECT_EQ(Tracked::alive - alive_before, 4);
    EXPECT_EQ(a[2].value, 3);
  }
  EXPECT_EQ(Tracked::alive, alive_before);
}
