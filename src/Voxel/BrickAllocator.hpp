#pragma once
#include <iostream>
#include <vector>
#include <algorithm>

struct MemorySegment {
    uint32_t offset;
    uint32_t size;

    bool operator<(const MemorySegment& other) const {
        return offset < other.offset;
    }
};

class BrickAllocator {
public:
    BrickAllocator(uint32_t capacity)
        : capacity(capacity)
    {
        // РЕЗЕРВИРУЕМ НУЛЕВОЙ БРИК ПОД ВОЗДУХ:
        // Начинаем пул свободных адресов строго с 1, уменьшая общую емкость на 1.
        if (capacity > 1) {
            freeSegments.push_back({ 1, capacity - 1 });
        }

        // Помещаем в аллоцированные фиктивный сегмент для индекса 0, 
        // чтобы аллокатор физически не мог его никому отдать.
        allocatedSegments.push_back({ 0, 1 });
    }

    bool Allocate(uint32_t count, MemorySegment& result)
    {
        if (count == 0) return false;

        for (size_t i = 0; i < freeSegments.size(); ++i)
        {
            MemorySegment& segment = freeSegments[i];

            if (segment.size < count)
                continue;

            result.offset = segment.offset;
            result.size = count;

            allocatedSegments.push_back(result);

            if (segment.size == count)
            {
                freeSegments.erase(freeSegments.begin() + i);
            }
            else
            {
                segment.offset += count;
                segment.size -= count;
            }

            return true;
        }

        std::cout << "[BrickAllocator]: Out of brick VRAM memory! Requested: " << count << std::endl;
        return false;
    }

    void Free(MemorySegment segment)
    {
        if (segment.size == 0) return;

        // Защита, чтобы случайно не освободили зарезервированный нулевой брик
        if (segment.offset == 0) return;

        // Удаляем из списка активных
        auto itAlloc = std::remove_if(allocatedSegments.begin(), allocatedSegments.end(),
            [&segment](const MemorySegment& s) {
                return s.offset == segment.offset && s.size == segment.size;
            });
        if (itAlloc != allocatedSegments.end()) {
            allocatedSegments.erase(itAlloc, allocatedSegments.end());
        }

        // Возвращаем в пул свободных и сразу объединяем соседей
        freeSegments.push_back(segment);
        MergeFreeSegments();
    }

    uint32_t GetCapacity() const { return capacity; }

private:
    uint32_t capacity;
    std::vector<MemorySegment> freeSegments;
    std::vector<MemorySegment> allocatedSegments;

    void MergeFreeSegments()
    {
        if (freeSegments.empty()) return;

        std::sort(freeSegments.begin(), freeSegments.end());

        std::vector<MemorySegment> merged;
        merged.reserve(freeSegments.size());

        MemorySegment current = freeSegments[0];

        for (size_t i = 1; i < freeSegments.size(); ++i)
        {
            if (current.offset + current.size == freeSegments[i].offset)
            {
                current.size += freeSegments[i].size;
            }
            else
            {
                merged.push_back(current);
                current = freeSegments[i];
            }
        }
        merged.push_back(current);
        freeSegments = std::move(merged);
    }
};