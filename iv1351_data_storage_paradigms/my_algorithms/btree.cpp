#include <algorithm>
#include <cstddef>
#include <variant>
#include "static_vector.cpp"
#include <vector>
#include <iostream>


template <class Key, class Value, std::size_t branch>
class BTree{
    private:
    struct Node {
        StaticVector<Key, branch> keys;
        StaticVector<Value, branch> values;
        StaticVector<Node *, branch + 1> children;
        bool is_leaf;
        
        Node(bool is_leaf) : is_leaf(is_leaf) {}

        std::size_t get_insertion_index(Key key){
            return static_cast<std::size_t>(std::lower_bound(keys.begin(), keys.end(), key) - keys.begin());
        }
    };
    Node *root_ = new Node(true);

    public:
    BTree() = default;
    ~BTree(){
        // must recursively delete everything
        delete root_;
    }
    void insert(Key key, Value value){
        std::vector<std::pair<Node *, std::size_t>> stack;
        Node *current = root_;
        bool overflow = false;
        while (true){
            std::size_t insertion_index = current->get_insertion_index(key);
            if (insertion_index < current->keys.size() && current->keys[insertion_index] == key) return;
            if (current->is_leaf){
                if (current->keys.full()){
                    overflow = true;
                }
                else{
                    current->keys.insert(insertion_index, key);
                    current->values.insert(insertion_index, value);
                }
                break;
            }
            stack.push_back({current, insertion_index});
            current = current->children[insertion_index];
        }

        std::cout << "Keys: " << root_->keys << std::endl;
        std::cout << "Overflow: " << (overflow ? "true" : "false") << std::endl;

        
        while (overflow){
            const std::size_t middle = (branch + 1) / 2;
            const std::ptrdiff_t middle_delta_addr = static_cast<std::ptrdiff_t>(middle);
            Node *right = new Node();
            right->keys.assign(current->keys.begin() + middle_delta_addr, current->keys.end());
            right->values.assign()
            // half-written here
        }
        
    }
};