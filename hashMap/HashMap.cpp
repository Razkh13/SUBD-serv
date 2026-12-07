#include <iostream>
#include "HashMap.h"
using std::string;
using std::cout;
using std::endl;

template struct HashMap<int>;
template struct HashMap<string>;

template<typename V>
int HashMap<V>::hash(const string& key) const {
    int p = 31;
    unsigned int hashKey = 0;
    for (char simbol : key) {
        hashKey = hashKey * p + simbol;
    }

    return hashKey % capacity;
}

template<typename V>
void HashMap<V>::init() {
    hashmap = new Element<V>*[capacity]{};
}
    
template<typename V>
void HashMap<V>::realloc() {
    if ((realZanyto * 100) / capacity < maxNorm) {
        return;
    }
    
    int oldCap = capacity;
    capacity = oldCap * 2;                   
    Element<V>** newMap = new Element<V>*[capacity]{};

    for (int i = 0; i < oldCap; ++i) {
        Element<V>* ptr = hashmap[i];
        while (ptr) {
            Element<V>* next = ptr->next;
            int hashedPtr = hash(ptr->key);           
            ptr->next = newMap[hashedPtr];
            newMap[hashedPtr] = ptr;
            ptr = next;
        }
    }

    delete[] hashmap;
    hashmap = newMap;
}

template<typename V>
void HashMap<V>::put(const string& key, const V& value) {
    realloc();
    int hashed = hash(key);

    for (Element<V>* ptr = hashmap[hashed]; ptr; ptr = ptr->next) {
        if (ptr->key == key) {
            ptr->value = value; 
            return;
        }
    }

    hashmap[hashed] = new Element<V>{key, value, hashmap[hashed]};
    realZanyto++;
}

template<typename V>
bool HashMap<V>::remove(const string& key) {
    int hashed = hash(key);
    Element<V>* prev = nullptr;

    for (Element<V>* ptr = hashmap[hashed]; ptr; ptr = ptr->next) {
        if (ptr->key == key) {
            if (prev) {
                prev->next = ptr->next;
            } else {
                hashmap[hashed] = ptr->next;
            }  

            delete ptr;
            realZanyto--;
            return true;
        }
        prev = ptr;
    }
    return false;
}

template<typename V>
V* HashMap<V>::get(const string& key) {
    int hashed = hash(key);
    for (Element<V>* ptr = hashmap[hashed]; ptr; ptr = ptr->next) {
        if (ptr->key == key) {
            return &(ptr->value);
        } 
    }
    
    return nullptr;
}

template<typename V>
void HashMap<V>::items() {
    for (int i = 0; i < capacity; i++) {
        Element<V>* ptr = hashmap[i];
        while (ptr) {
            if (ptr->key != "_id") {
                cout << ptr->key << " со значением: " << ptr->value << endl;
            }
            ptr = ptr->next;
        }
    }
}

template<typename V>
HashMap<V>::~HashMap() {
    if (!hashmap) {
        return;
    }
    for (int i = 0; i < capacity; i++) {
        Element<V>* ptr = hashmap[i];
        while (ptr) {
            Element<V>* SecPtr = ptr->next; delete ptr; ptr = SecPtr;
        }
    }
    delete[] hashmap;
}
