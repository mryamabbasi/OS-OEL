#include <iostream>
#include <vector>
#include <string>
#include <iomanip>
#include <algorithm>
#include <cstdlib>
#include <ctime>

using namespace std;

struct Block {
    int id;
    int start;
    int size;
    bool isFree;
    string pid;
};

class MemoryAllocator {
private:
    vector<Block> memory;
    string algorithmName;
    int nextFitPointer; // used only for Next-Fit

public:
    MemoryAllocator(const vector<int>& blockSizes, string name) {
        algorithmName = name;
        nextFitPointer = 0;

        int startAddress = 0;
        for (int i = 0; i < (int)blockSizes.size(); i++) {
            Block b;
            b.id = i;
            b.start = startAddress;
            b.size = blockSizes[i];
            b.isFree = true;
            b.pid = "-";
            memory.push_back(b);
            startAddress += blockSizes[i];
        }
    }

    void updateBlockIDs() {
        for (int i = 0; i < (int)memory.size(); i++) {
            memory[i].id = i;
        }
    }

    void printMemoryState(string operation) {
        cout << "\n=============================================================\n";
        cout << "Algorithm: " << algorithmName << "\n";
        cout << "Operation: " << operation << "\n";
        cout << "=============================================================\n";

        cout << left << setw(10) << "BlockID"
             << setw(15) << "StartAddr"
             << setw(12) << "Size(KB)"
             << setw(15) << "Status"
             << setw(12) << "PID" << "\n";

        cout << "-------------------------------------------------------------\n";

        for (const auto& block : memory) {
            cout << left << setw(10) << block.id
                 << setw(15) << block.start
                 << setw(12) << block.size
                 << setw(15) << (block.isFree ? "FREE" : "ALLOCATED")
                 << setw(12) << block.pid << "\n";
        }
        cout << "=============================================================\n";
    }

    void splitBlock(int index, int requestSize, string pid) {
        int remaining = memory[index].size - requestSize;

        if (remaining > 20) {
            Block allocatedPart = memory[index];
            allocatedPart.size = requestSize;
            allocatedPart.isFree = false;
            allocatedPart.pid = pid;

            Block freePart;
            freePart.start = memory[index].start + requestSize;
            freePart.size = remaining;
            freePart.isFree = true;
            freePart.pid = "-";

            memory[index] = allocatedPart;
            memory.insert(memory.begin() + index + 1, freePart);
            updateBlockIDs();
        } else {
            memory[index].isFree = false;
            memory[index].pid = pid;
        }
    }

    void mergeFreeBlocks() {
        for (int i = 0; i < (int)memory.size() - 1; ) {
            if (memory[i].isFree && memory[i + 1].isFree) {
                cout << "Merge occurred: Block " << memory[i].id
                     << " and Block " << memory[i + 1].id
                     << " merged into one larger free block.\n";

                memory[i].size += memory[i + 1].size;
                memory.erase(memory.begin() + i + 1);
                updateBlockIDs();
            } else {
                i++;
            }
        }
    }

    bool allocateFirstFit(string pid, int requestSize) {
        for (int i = 0; i < (int)memory.size(); i++) {
            if (memory[i].isFree && memory[i].size >= requestSize) {
                splitBlock(i, requestSize, pid);
                return true;
            }
        }
        return false;
    }

    bool allocateNextFit(string pid, int requestSize) {
        int n = memory.size();
        int count = 0;
        int i = nextFitPointer;

        while (count < n) {
            if (memory[i].isFree && memory[i].size >= requestSize) {
                splitBlock(i, requestSize, pid);
                nextFitPointer = i;
                return true;
            }
            i = (i + 1) % memory.size();
            count++;
        }
        return false;
    }

    bool allocateBestFit(string pid, int requestSize) {
        int bestIndex = -1;
        int bestSize = 1e9;

        for (int i = 0; i < (int)memory.size(); i++) {
            if (memory[i].isFree && memory[i].size >= requestSize) {
                if (memory[i].size < bestSize) {
                    bestSize = memory[i].size;
                    bestIndex = i;
                }
            }
        }

        if (bestIndex != -1) {
            splitBlock(bestIndex, requestSize, pid);
            return true;
        }
        return false;
    }

    bool allocateWorstFit(string pid, int requestSize) {
        int worstIndex = -1;
        int worstSize = -1;

        for (int i = 0; i < (int)memory.size(); i++) {
            if (memory[i].isFree && memory[i].size >= requestSize) {
                if (memory[i].size > worstSize) {
                    worstSize = memory[i].size;
                    worstIndex = i;
                }
            }
        }

        if (worstIndex != -1) {
            splitBlock(worstIndex, requestSize, pid);
            return true;
        }
        return false;
    }

    bool allocate(string pid, int requestSize) {
        bool success = false;

        if (algorithmName == "First-Fit") {
            success = allocateFirstFit(pid, requestSize);
        } else if (algorithmName == "Next-Fit") {
            success = allocateNextFit(pid, requestSize);
        } else if (algorithmName == "Best-Fit") {
            success = allocateBestFit(pid, requestSize);
        } else if (algorithmName == "Worst-Fit") {
            success = allocateWorstFit(pid, requestSize);
        }

        if (success) {
            printMemoryState("Allocated " + pid + " (" + to_string(requestSize) + " KB)");
        } else {
            cout << "\nAllocation failed for " << pid << " (" << requestSize
                 << " KB) in " << algorithmName << ".\n";
            printMemoryState("Allocation FAILED for " + pid + " (" + to_string(requestSize) + " KB)");
        }

        return success;
    }

    bool deallocate(string pid) {
        for (int i = 0; i < (int)memory.size(); i++) {
            if (!memory[i].isFree && memory[i].pid == pid) {
                memory[i].isFree = true;
                memory[i].pid = "-";
                cout << "\nDeallocated process " << pid << " from Block " << memory[i].id << ".\n";
                mergeFreeBlocks();
                printMemoryState("Deallocated " + pid);
                return true;
            }
        }

        cout << "\nProcess " << pid << " not found for deallocation.\n";
        return false;
    }

    void fragmentationReport() {
        int totalFreeMemory = 0;
        int freeBlocks = 0;
        int largestFreeBlock = 0;

        for (const auto& block : memory) {
            if (block.isFree) {
                totalFreeMemory += block.size;
                freeBlocks++;
                largestFreeBlock = max(largestFreeBlock, block.size);
            }
        }

        bool externalFragmentation = false;

        // Simple condition:
        // if total free memory exists in chunks and largest block is smaller than total free,
        // fragmentation exists
        if (freeBlocks > 1 && largestFreeBlock < totalFreeMemory) {
            externalFragmentation = true;
        }

        cout << "\n**************** Fragmentation Report (" << algorithmName << ") ****************\n";
        cout << "Total Free Memory     : " << totalFreeMemory << " KB\n";
        cout << "Number of Free Blocks : " << freeBlocks << "\n";
        cout << "Largest Free Block    : " << largestFreeBlock << " KB\n";
        cout << "External Fragmentation: " << (externalFragmentation ? "YES" : "NO") << "\n";
        cout << "********************************************************************\n";
    }

    void stressTest(int requests = 10) {
        cout << "\n================ Stress Test for " << algorithmName << " ================\n";
        for (int i = 1; i <= requests; i++) {
            int reqSize = 10 + rand() % 141; // 10 to 150
            string pid = "R" + to_string(i);
            allocate(pid, reqSize);
        }
        fragmentationReport();
    }
};

int main() {
    srand((unsigned)time(0));

    // 10 blocks, total = 1024 KB
    vector<int> initialBlocks = {80, 120, 60, 150, 90, 110, 70, 130, 100, 114};

    MemoryAllocator firstFit(initialBlocks, "First-Fit");
    MemoryAllocator nextFit(initialBlocks, "Next-Fit");
    MemoryAllocator bestFit(initialBlocks, "Best-Fit");
    MemoryAllocator worstFit(initialBlocks, "Worst-Fit");

    vector<MemoryAllocator*> allocators = {&firstFit, &nextFit, &bestFit, &worstFit};

    for (auto allocator : allocators) {
        allocator->printMemoryState("Initial Memory Layout");

        // Main simulation
        allocator->allocate("P1", 95);
        allocator->allocate("P2", 40);
        allocator->allocate("P3", 130);
        allocator->deallocate("P2");
        allocator->allocate("P4", 60);
        allocator->allocate("P5", 200);
        allocator->deallocate("P1");
        allocator->allocate("P6", 300);
        allocator->allocate("P7", 500); // likely to fail

        allocator->fragmentationReport();

        // Stress test
        allocator->stressTest(10);
    }

    return 0;
}