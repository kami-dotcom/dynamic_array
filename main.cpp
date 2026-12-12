#include <iostream>
#include <utility>

#include "array.h"

struct Noisy {
  explicit Noisy(int v) : value(v) {}
  Noisy(const Noisy& other) : value(other.value) {
    std::cout << "  copy " << value << '\n';
  }
  Noisy(Noisy&& other) noexcept : value(other.value) {
    std::cout << "  move " << value << '\n';
  }

  int value;
};

static void RunPdfExample() {
  Array<int> a;
  for (int i = 0; i < 10; ++i) {
    a.insert(i + 1);
  }
  for (int i = 0; i < a.size(); ++i) {
    a[i] *= 2;
  }
  for (auto it = a.iterator(); it.hasNext(); it.next()) {
    std::cout << it.get() << std::endl;
  }
}

static void RunCopyMoveDemo() {
  Array<Noisy> a(2);

  std::cout << "a.insert(Noisy(1));             // free space\n";
  a.insert(Noisy(1));
  std::cout << "a.insert(Noisy(2));             // free space\n";
  a.insert(Noisy(2));
  std::cout << "a.insert(Noisy(3));             // full: Grow()\n";
  a.insert(Noisy(3));

  std::cout << "Array<Noisy> b = a;             // copy constructor\n";
  Array<Noisy> b = a;

  std::cout << "Array<Noisy> c = std::move(a);  // move constructor\n";
  Array<Noisy> c = std::move(a);

  std::cout << "b = std::move(c);               // operator= with rvalue\n";
  b = std::move(c);

  std::cout << "a = b;                          // operator= with lvalue\n";
  a = b;
}

int main() {
  std::cout << "== PDF example ==\n";
  RunPdfExample();

  std::cout << "\n== Copies and moves ==\n";
  RunCopyMoveDemo();
  return 0;
}
