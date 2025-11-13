#include <iostream>
#include <cstdlib>
#include <string.h>
#include <unordered_map>
#include <fstream>
#include <bitset>
using namespace std;

#define io ios_base::sync_with_stdio(0); cin.tie(0); cout.tie(0);

unordered_map<char, string> hashmap;

struct huffnode {
    char character;
    unsigned int freq;
    struct huffnode *left, *right;
};
typedef struct huffnode *NODE;

struct Minheap {
    unsigned short size, capacity;
    NODE *array;
};
typedef struct Minheap *HEAP;

// ------------------- Node Creation -------------------
NODE newleafnode(char c, int f) {
    NODE tmp = new huffnode;
    tmp->character = c;
    tmp->freq = f;
    tmp->left = tmp->right = nullptr;
    return tmp;
}

NODE newinternalnode(int f) {
    NODE tmp = new huffnode;
    tmp->character = 0;
    tmp->freq = f;
    tmp->left = tmp->right = nullptr;
    return tmp;
}

// ------------------- Heap Functions -------------------
void swap(NODE *a, int i, int j) {
    NODE tmp = a[i];
    a[i] = a[j];
    a[j] = tmp;
}

void heapify(HEAP heap) {
    int i, j, k;
    unsigned short n = heap->size;
    NODE *a = heap->array;
    for (i = n / 2; i >= 1; i--) {
        j = 2 * i;
        if (j + 1 <= n && a[j]->freq > a[j + 1]->freq) j = j + 1;
        if (a[i]->freq > a[j]->freq) {
            swap(a, i, j);
            while (2 * j <= n) {
                int left = 2 * j, right = 2 * j + 1;
                int smallest = j;
                if (left <= n && a[left]->freq < a[smallest]->freq) smallest = left;
                if (right <= n && a[right]->freq < a[smallest]->freq) smallest = right;
                if (smallest != j) {
                    swap(a, j, smallest);
                    j = smallest;
                } else break;
            }
        }
    }
}

NODE mintop(HEAP heap) {
    NODE top = heap->array[1];
    heap->array[1] = heap->array[heap->size--];
    heapify(heap);
    return top;
}

void insertnode(HEAP heap, NODE leftchild, NODE rightchild, int f) {
    NODE tmp = newinternalnode(f);
    tmp->left = leftchild;
    tmp->right = rightchild;
    heap->array[++heap->size] = tmp;
    heapify(heap);
}

// ------------------- Huffman Tree -------------------
void huffman_tree(HEAP heap) {
    while (heap->size > 1) {
        NODE left_child = mintop(heap);
        NODE right_child = mintop(heap);
        insertnode(heap, left_child, right_child, left_child->freq + right_child->freq);
    }
}

void assign_codes(NODE root, string str) {
    if (!root) return;
    if (!root->left && !root->right) {
        hashmap[root->character] = str;
    } else {
        assign_codes(root->left, str + "0");
        assign_codes(root->right, str + "1");
    }
}

// ------------------- MAIN -------------------
int main(int argc, char *argv[]) {
    io
    if (argc != 2) {
        cout << "Usage: c.exe <inputfile>\n";
        return 1;
    }

    string in = argv[1];
    string filetype = in.substr(in.find_last_of(".") + 1);
    cout << "Processing file type: " << filetype << "\n";
    string out = in.substr(0, in.find_last_of(".")) + "-compressed.bin";

    ifstream inputFile(in, ios::binary);
    if (!inputFile) {
        cout << "Error: Unable to open input file.\n";
        return 2;
    }

    unordered_map<char, int> freq;
    char ch;
    while (inputFile.get(ch)) {
        freq[ch]++;
    }

    if (freq.empty()) {
        cout << "Error: File is empty.\n";
        return 3;
    }

    inputFile.clear();
    inputFile.seekg(0, ios::beg);

    HEAP heap = new Minheap;
    heap->capacity = freq.size() + 1;
    heap->size = 0;
    heap->array = new NODE[heap->capacity];

    for (auto &entry : freq) {
        heap->array[++heap->size] = newleafnode(entry.first, entry.second);
    }

    heapify(heap);
    huffman_tree(heap);
    assign_codes(heap->array[1], "");

    // Encode data
    string encoded = "";
    while (inputFile.get(ch)) {
        encoded += hashmap[ch];
    }

    int padding = (8 - encoded.length() % 8) % 8;
    for (int i = 0; i < padding; i++) encoded = "0" + encoded;

    ofstream outputFile(out, ios::binary);
    if (!outputFile) {
        cout << "Error: Unable to create output file.\n";
        return 4;
    }

    // --- Write HEADER ---
    // File type
    outputFile.put(filetype.length() + '0');
    outputFile.write(filetype.c_str(), filetype.length());
    outputFile.put('\0');

    // Huffman map (char + code + null)
    for (auto &entry : hashmap) {
        outputFile.put(entry.first);
        outputFile.write(entry.second.c_str(), entry.second.length());
        outputFile.put('\0');
    }

    // End of map marker
    outputFile.put('\0');
    // Padding
    outputFile.put(padding + '0');
    outputFile.put('\0');
    outputFile.put('\0');

    // --- Write ENCODED DATA ---
    for (size_t i = 0; i < encoded.length(); i += 8) {
        bitset<8> byte(encoded.substr(i, 8));
        unsigned char val = static_cast<unsigned char>(byte.to_ulong());
        outputFile.put(val);
    }

    cout << "✅ Compression successful!\nOutput: " << out << "\n";
    inputFile.close();
    outputFile.close();

    return 0;
}
