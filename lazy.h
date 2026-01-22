#pragma once
#pragma once
#include <functional>
#include <memory>
#include <optional>
#include <stdexcept>

template<typename T>
class LazyValue {
private:
    mutable std::optional<T> cachedValue;
    std::function<T()> computation;
    mutable bool computed = false;

public:
    explicit LazyValue(std::function<T()> comp) : computation(std::move(comp)) {}

    // Запрещаем копирование
    LazyValue(const LazyValue&) = delete;
    LazyValue& operator=(const LazyValue&) = delete;

    // Разрешаем перемещение
    LazyValue(LazyValue&&) = default;
    LazyValue& operator=(LazyValue&&) = default;

    const T& get() const {
        if (!computed) {
            cachedValue = computation();
            computed = true;
        }
        return *cachedValue;
    }

    bool isComputed() const { return computed; }

    void reset() {
        computed = false;
        cachedValue.reset();
    }

    void recompute(std::function<T()> newComputation) {
        computation = std::move(newComputation);
        reset();
    }
};

// Ленивая последовательность
template<typename T>
class LazySequence {
private:
    class Iterator {
    private:
        const LazySequence* sequence;
        size_t index;

    public:
        Iterator(const LazySequence* seq, size_t idx) : sequence(seq), index(idx) {}

        T operator*() const {
            return (*sequence)[index];
        }

        Iterator& operator++() {
            ++index;
            return *this;
        }

        bool operator!=(const Iterator& other) const {
            return index != other.index;
        }
    };

    std::vector<LazyValue<T>> lazyValues;

public:
    LazySequence() = default;

    void add(std::function<T()> computation) {
        lazyValues.emplace_back(std::move(computation));
    }

    T operator[](size_t index) const {
        if (index >= lazyValues.size()) {
            throw std::out_of_range("LazySequence index out of range");
        }
        return lazyValues[index].get();
    }

    size_t size() const { return lazyValues.size(); }

    Iterator begin() const { return Iterator(this, 0); }
    Iterator end() const { return Iterator(this, lazyValues.size()); }

    bool isComputed(size_t index) const {
        if (index >= lazyValues.size()) return false;
        return lazyValues[index].isComputed();
    }

    void resetAll() {
        for (auto& lazy : lazyValues) {
            lazy.reset();
        }
    }

    void recompute(size_t index, std::function<T()> newComputation) {
        if (index >= lazyValues.size()) {
            throw std::out_of_range("LazySequence index out of range");
        }
        lazyValues[index].recompute(std::move(newComputation));
    }
};