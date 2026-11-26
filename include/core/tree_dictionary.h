#ifndef TREE_DICTIONARY_H
#define TREE_DICTIONARY_H

#include "core/bst.h"
#include <stdexcept>

// Пара ключ-значение. Пары сравниваются только по ключу, поэтому значение можно менять,
// не нарушая порядок в дереве (отсюда mutable).
template <class TKey, class TValue>
struct KeyValue {
    TKey key;
    mutable TValue value;

    bool operator<(const KeyValue& other) const { return key < other.key; }
};

// Ассоциативный массив: каждому ключу соответствует ровно одно значение
template <class TKey, class TValue>
class IDictionary : public IEnumerable<KeyValue<TKey, TValue>> {
    public:
        virtual size_t get_count() const = 0;
        virtual bool contains_key(const TKey& key) const = 0;

        // Значение по ключу; если ключа нет - std::out_of_range
        virtual const TValue& get(const TKey& key) const = 0;
        virtual TValue& get(const TKey& key) = 0;

        // Добавляет пару; если ключ уже есть - std::invalid_argument
        virtual void add(const TKey& key, const TValue& value) = 0;
        // Удаляет пару; если ключа нет - std::out_of_range
        virtual void remove(const TKey& key) = 0;
};

// Словарь на AVL-дереве из ЛР-2: операции за O(log n), перебор по возрастанию ключей.
// TValue нужен конструктор по умолчанию: для поиска строится пара-образец с пустым значением.
template <class TKey, class TValue>
class TreeDictionary : public IDictionary<TKey, TValue> {
    private:
        using Entry = KeyValue<TKey, TValue>;

        BinarySearchTree<Entry> entries;

        const Entry& entry_at(const TKey& key) const { return entries.find(Entry{key, TValue()}); }
    public:
        size_t get_count() const override { return entries.get_count(); }

        bool contains_key(const TKey& key) const override {
            return entries.contains(Entry{key, TValue()});
        }

        const TValue& get(const TKey& key) const override { return entry_at(key).value; }
        TValue& get(const TKey& key) override { return entry_at(key).value; }

        void add(const TKey& key, const TValue& value) override {
            if (!entries.insert(Entry{key, value})) throw std::invalid_argument("Key already exists");
        }

        void remove(const TKey& key) override {
            if (!entries.remove(Entry{key, TValue()})) throw std::out_of_range("Key not found");
        }

        UnqPtr<IEnumerator<Entry>> get_enumerator() const override {
            return entries.get_enumerator();
        }
};

#endif
