#ifndef DYNAMIC_ARRAY_ARRAY_H_
#define DYNAMIC_ARRAY_ARRAY_H_

#include <cassert>
#include <cstdlib>
#include <new>
#include <utility>

template <typename T>
class Array final {
 public:
  class Iterator {
   public:
    const T& get() const { return (*array_)[index_]; }
    void set(const T& value) { (*array_)[index_] = value; }
    void next() { index_ += step_; }
    bool hasNext() const { return index_ >= 0 && index_ < array_->size(); }

   private:
    friend class Array<T>;

    Iterator(Array* array, int index, int step)
        : array_(array), index_(index), step_(step) {}

    Array* array_;
    int index_;
    int step_;
  };

  class ConstIterator {
   public:
    const T& get() const { return (*array_)[index_]; }
    void next() { index_ += step_; }
    bool hasNext() const { return index_ >= 0 && index_ < array_->size(); }

   private:
    friend class Array<T>;

    ConstIterator(const Array* array, int index, int step)
        : array_(array), index_(index), step_(step) {}

    const Array* array_;
    int index_;
    int step_;
  };

  Array();
  explicit Array(int capacity);
  Array(const Array& other);
  Array(Array&& other) noexcept;
  Array& operator=(Array other) noexcept;
  ~Array();

  int insert(const T& value);
  int insert(int index, const T& value);
  void remove(int index);

  const T& operator[](int index) const {
    assert(index >= 0 && index < size_);
    return data_[index];
  }
  T& operator[](int index) {
    assert(index >= 0 && index < size_);
    return data_[index];
  }

  int size() const { return size_; }
  int capacity() const { return capacity_; }

  Iterator iterator() { return Iterator(this, 0, 1); }
  ConstIterator iterator() const { return ConstIterator(this, 0, 1); }
  Iterator reverseIterator() { return Iterator(this, size_ - 1, -1); }
  ConstIterator reverseIterator() const {
    return ConstIterator(this, size_ - 1, -1);
  }

 private:
  static constexpr int kDefaultCapacity = 8;
  static constexpr int kGrowthFactor = 2;

  static T* Allocate(int capacity);
  void Grow();
  void Swap(Array& other) noexcept;

  T* data_;
  int size_;
  int capacity_;
};

template <typename T>
Array<T>::Array() : Array(kDefaultCapacity) {}

template <typename T>
Array<T>::Array(int capacity) : data_(nullptr), size_(0), capacity_(0) {
  assert(capacity >= 0);
  if (capacity > 0) {
    data_ = Allocate(capacity);
    capacity_ = capacity;
  }
}

template <typename T>
Array<T>::Array(const Array& other) : Array(other.capacity_) {
  for (int i = 0; i < other.size_; ++i) {
    new (data_ + i) T(other.data_[i]);
    ++size_;
  }
}

template <typename T>
Array<T>::Array(Array&& other) noexcept
    : data_(other.data_), size_(other.size_), capacity_(other.capacity_) {
  other.data_ = nullptr;
  other.size_ = 0;
  other.capacity_ = 0;
}

template <typename T>
Array<T>& Array<T>::operator=(Array other) noexcept {
  Swap(other);
  return *this;
}

template <typename T>
Array<T>::~Array() {
  for (int i = 0; i < size_; ++i) {
    data_[i].~T();
  }
  std::free(data_);
}

template <typename T>
int Array<T>::insert(const T& value) {
  return insert(size_, value);
}

template <typename T>
int Array<T>::insert(int index, const T& value) {
  assert(index >= 0 && index <= size_);

  T value_copy(value);

  if (size_ == capacity_) {
    Grow();
  }

  for (int i = size_; i > index; --i) {
    new (data_ + i) T(std::move(data_[i - 1]));
    data_[i - 1].~T();
  }
  new (data_ + index) T(std::move(value_copy));
  ++size_;
  return index;
}

template <typename T>
void Array<T>::remove(int index) {
  assert(index >= 0 && index < size_);

  data_[index].~T();
  for (int i = index; i < size_ - 1; ++i) {
    new (data_ + i) T(std::move(data_[i + 1]));
    data_[i + 1].~T();
  }
  --size_;
}

template <typename T>
T* Array<T>::Allocate(int capacity) {
  void* memory = std::malloc(sizeof(T) * static_cast<std::size_t>(capacity));
  if (memory == nullptr) {
    throw std::bad_alloc();
  }
  return static_cast<T*>(memory);
}

template <typename T>
void Array<T>::Grow() {
  const int new_capacity = capacity_ > 0 ? capacity_ * kGrowthFactor : 1;
  T* new_data = Allocate(new_capacity);

  for (int i = 0; i < size_; ++i) {
    new (new_data + i) T(std::move(data_[i]));
    data_[i].~T();
  }

  std::free(data_);
  data_ = new_data;
  capacity_ = new_capacity;
}

template <typename T>
void Array<T>::Swap(Array& other) noexcept {
  T* temp_data = data_;
  data_ = other.data_;
  other.data_ = temp_data;

  int temp_size = size_;
  size_ = other.size_;
  other.size_ = temp_size;

  int temp_capacity = capacity_;
  capacity_ = other.capacity_;
  other.capacity_ = temp_capacity;
}

#endif
