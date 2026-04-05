#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <cstdint>

struct ListNode {
    ListNode* prev = nullptr;
    ListNode* next = nullptr;
    ListNode* rand = nullptr;
    std::string data;
};

class List {
public:
    ListNode* head = nullptr;
    ListNode* tail = nullptr;
    int count = 0;

    void AddNode(const std::string& data) {
        ListNode* node = new ListNode();
        node->data = data;
        if (!head) {
            head = tail = node;
        } else {
            tail->next = node;
            node->prev = tail;
            tail = node;
        }
        count++;
    }

    void SetRandPointer(int index, int randIndex) {
        ListNode* node = GetNodeByIndex(index);
        if (randIndex >= 0 && randIndex < count) {
            node->rand = GetNodeByIndex(randIndex);
        }
    }

    ListNode* GetNodeByIndex(int index) {
        ListNode* current = head;
        for (int i = 0; i < index && current; ++i) {
            current = current->next;
        }
        return current;
    }

    void Serialize(const std::string& filename) {
        std::ofstream file(filename, std::ios::binary);
        if (!file) {
            throw std::runtime_error("Cannot open file for writing");
        }

        file.write(reinterpret_cast<const char*>(&count), sizeof(int));

        std::vector<int> randIndices;
        ListNode* current = head;
        while (current) {
            int randIndex = -1;
            if (current->rand) {
                randIndex = GetIndexByPointer(current->rand);
            }
            randIndices.push_back(randIndex);
            current = current->next;
        }

        current = head;
        while (current) {
            int dataLen = current->data.size();
            file.write(reinterpret_cast<const char*>(&dataLen), sizeof(int));
            file.write(current->data.c_str(), dataLen);
            current = current->next;
        }

        for (int idx : randIndices) {
            file.write(reinterpret_cast<const char*>(&idx), sizeof(int));
        }

        file.close();
    }

    int GetIndexByPointer(ListNode* ptr) {
        ListNode* current = head;
        int index = 0;
        while (current) {
            if (current == ptr) return index;
            current = current->next;
            ++index;
        }
        return -1;
    }

    void Deserialize(const std::string& filename) {
        std::ifstream file(filename, std::ios::binary);
        if (!file) {
            throw std::runtime_error("Cannot open file for reading");
        }

        int storedCount = 0;
        file.read(reinterpret_cast<char*>(&storedCount), sizeof(int));

        std::vector<ListNode*> nodes;
        std::vector<std::string> datas;
        std::vector<int> randIndices;

        for (int i = 0; i < storedCount; ++i) {
            int dataLen = 0;
            file.read(reinterpret_cast<char*>(&dataLen), sizeof(int));
            std::string data(dataLen, '\0');
            file.read(&data[0], dataLen);
            datas.push_back(data);
        }

        for (int i = 0; i < storedCount; ++i) {
            int randIdx = 0;
            file.read(reinterpret_cast<char*>(&randIdx), sizeof(int));
            randIndices.push_back(randIdx);
        }

        file.close();

        for (const auto& data : datas) {
            AddNode(data);
        }

        ListNode* current = head;
        int idx = 0;
        while (current) {
            int randIdx = randIndices[idx];
            if (randIdx >= 0 && randIdx < storedCount) {
                current->rand = GetNodeByIndex(randIdx);
            }
            current = current->next;
            ++idx;
        }
    }

    void Free() {
        ListNode* current = head;
        while (current) {
            ListNode* next = current->next;
            delete current;
            current = next;
        }
        head = tail = nullptr;
        count = 0;
    }
};

ListNode* BuildListFromFile(const std::string& filename) {
    std::ifstream file(filename);
    if (!file) {
        throw std::runtime_error("Cannot open input file");
    }

    List list;
    std::string line;
    std::vector<std::pair<std::string, int>> nodeData;

    while (std::getline(file, line)) {
        if (line.empty()) continue;
        
        size_t semicolonPos = line.rfind(';');
        if (semicolonPos == std::string::npos) {
            continue;
        }

        std::string data = line.substr(0, semicolonPos);
        std::string randIdxStr = line.substr(semicolonPos + 1);
        int randIdx = std::stoi(randIdxStr);

        nodeData.push_back({data, randIdx});
    }

    file.close();

    for (const auto& nd : nodeData) {
        list.AddNode(nd.first);
    }

    for (size_t i = 0; i < nodeData.size(); ++i) {
        list.SetRandPointer(i, nodeData[i].second);
    }

    list.Serialize("outlet.out");

    return list.head;
}

int main() {
    try {
        ListNode* head = BuildListFromFile("inlet.in");

        List list2;
        list2.head = head;
        
        ListNode* current = head;
        while (current) {
            list2.count++;
            current = current->next;
        }

        current = head;
        while (current) {
            std::cout << "Data: " << current->data;
            if (current->rand) {
                std::cout << ", Rand: " << current->rand->data;
            } else {
                std::cout << ", Rand: nullptr";
            }
            std::cout << std::endl;
            current = current->next;
        }

        std::cout << "\nDeserializing from outlet.out...\n";
        
        List restoredList;
        restoredList.Deserialize("outlet.out");

        current = restoredList.head;
        while (current) {
            std::cout << "Data: " << current->data;
            if (current->rand) {
                std::cout << ", Rand: " << current->rand->data;
            } else {
                std::cout << ", Rand: nullptr";
            }
            std::cout << std::endl;
            current = current->next;
        }

        restoredList.Free();

    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}
