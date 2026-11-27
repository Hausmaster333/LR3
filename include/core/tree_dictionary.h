#ifndef TREE_DICTIONARY_H
#define TREE_DICTIONARY_H

#include "core/bst.h"
#include <stdexcept>


template <class TKey, class TValue>
class IDictionary : public IEnumerable<KeyValue<TKey, TValue>> {
    public:
        virtual size_t get_count() const = 0;
        virtual bool contains_key(const TKey& key) const = 0;
        virtual const TValue& get(const TKey& key) const = 0;
        virtual TValue& get(const TKey& key) = 0;
        virtual void add(const TKey& key, const TValue& value) = 0;
        virtual void remove(const TKey& key) = 0;
};

template <class TKey, class TValue>
class TreeDictionary : public IDictionary<TKey, TValue> {
    private:
        using Entry = KeyValue<TKey, TValue>;

        BinarySearchTree<TKey, TValue> entries;

    public:
        size_t get_count() const override { return entries.get_count(); }

        bool contains_key(const TKey& key) const override {
            return entries.contains_key(key);
        }

        const TValue& get(const TKey& key) const override { return entries.find(key).value; }
        TValue& get(const TKey& key) override { return entries.find_value(key); }

        void add(const TKey& key, const TValue& value) override {
            if (!entries.insert(Entry{key, value})) throw std::invalid_argument("Key already exists");
        }

        void remove(const TKey& key) override {
            if (!entries.remove(key)) throw std::out_of_range("Key not found");
        }

        UnqPtr<IEnumerator<Entry>> get_enumerator() const override {
            return entries.get_enumerator();
        }
};

#endif
