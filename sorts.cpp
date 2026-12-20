#include <algorithm>
#include <cassert>
#include <cstdint>
#include <iostream>
#include <iomanip>
#include <random>
#include <set>
#include <vector>
#include <fstream>

struct Item {
    int key;
    int position;

    bool operator==(const Item& other) const {
        return key == other.key && position == other.position;
    }
};
using Array = std::vector<Item>;

struct Counts {
    std::uint64_t comparisons = 0;
    std::uint64_t writes = 0;

    bool less(const Item& first, const Item& second) {
        ++comparisons;
        return first.key < second.key;
    }

    void write(Item& target, const Item& value) {
        ++writes;
        target = value;
    }

    void exchange(Array& a, std::size_t first, std::size_t second) {
        if (first == second) {
            return;
        }

        Item saved = a[first];
        write(a[first], a[second]);
        write(a[second], saved);
    }
};

void insertion(Array& a, int left, int right, int first, Counts& counts) {
    for (int i = first + 1; i < right; ++i) {
        Item current = a[i];
        int j = i - 1;

        while (j >= left && counts.less(current, a[j])) {
            counts.write(a[j + 1], a[j]);
            --j;
        }

        if (j != i - 1) {
            counts.write(a[j + 1], current);
        }
    }
}

void siftDown(Array& a, int left, int heapSize, int root, Counts& c) {
    while (root * 2 + 1 < heapSize) {
        int child = 2 * root + 1;
        int rightChild = child + 1;

        if (rightChild < heapSize &&
            c.less(a[left + child], a[left + rightChild])) {
            child = rightChild;
        }

        if (!c.less(a[left + root], a[left + child])) {
            return;
        }

        c.exchange(a, left + root, left + child);

        root = child;
    }
}

void heapSort(Array& a, int left, int right, Counts& counts){
    int heapSize = right - left;
    for (int i = heapSize / 2; i > 0; --i) {
        siftDown(a, left, heapSize, i - 1, counts);
    }
    for (int size = heapSize - 1; size > 0; --size) {
        counts.exchange(a, left, left + size);

        siftDown(a, left, size, 0, counts);
    }
}

Item medianOfThree(Item first, Item second, Item third, Counts& counts) {
    if (counts.less(second, first)) {
        std::swap(first, second);
    }

    if (counts.less(third, second)) {
        std::swap(second, third);
    }

    if (counts.less(second, first)) {
        std::swap(first, second);
    }

    return second;
}

std::pair<int, int> partition(
    Array& a,
    int left,
    int right,
    Counts& counts
) {
    Item pivot = medianOfThree(
        a[left],
        a[left + (right - left) / 2],
        a[right - 1],
        counts
    );

    int i = left;
    int j = right - 1;

    while (i <= j) {
        while (i <= j && counts.less(a[i], pivot)) {
            ++i;
        }

        while (i <= j && counts.less(pivot, a[j])) {
            --j;
        }

        if (i <= j) {
            counts.exchange(a, i, j);
            ++i;
            --j;
        }
    }

    return {j + 1, i};
}

void introSort(Array& a, int left, int right, int depth, Counts& counts){
    while (right - left > 16) {
        if (depth == 0) {
            heapSort(a, left, right, counts);
            return;
        }
        --depth;

        std::pair<int, int> result =
            partition(a, left, right, counts);

        int leftEnd = result.first;
        int rightBegin = result.second;

        if (leftEnd - left < right - rightBegin) {
            introSort(a, left, leftEnd, depth, counts);
            left = rightBegin;
        }
        else {
            introSort(a, rightBegin, right, depth, counts);
            right = leftEnd;
        }
    }
    insertion(a, left, right, left, counts);
}

Counts introsort(Array& a) {
    Counts counts;

    int depth = 0;

    for (int n = static_cast<int>(a.size()); n > 1; n /= 2) {
        depth += 2;
    }

    introSort(a, 0, static_cast<int>(a.size()), depth, counts);

    return counts;
}

struct Run {
    int start;
    int length;
};

int min_run(int n) {
    int remainder = 0;

    while (n >= 64) {
        if (n % 2 != 0) {
            remainder = 1;
        }
        n /= 2;
    }

    return n + remainder;
}

int scanRun(Array& a, int left, int size, Counts& counts){
    if (left + 1 == size){
        return size;
    };

    int right = left + 2;

    if (counts.less(a[left + 1], a[left])) {
        while (right < size && counts.less(a[right], a[right - 1])) {
            ++right;
        }

        for (int i = left, j = right - 1; i < j; ++i, --j) {
            counts.exchange(a, i, j);
        }
    }    
    else {
        while (right < size && !counts.less(a[right], a[right - 1])) {
            ++right;
        }
    }

    return right;
}

void mergeAt(Array& a, Array& buffer, std::vector<Run>& runs,
             int index, Counts& counts) {
    int left = runs[index].start;
    int leftLength = runs[index].length;

    int middle = left + leftLength;
    int right = middle + runs[index + 1].length;

    for (int i = 0; i < leftLength; ++i) {
        counts.write(buffer[i], a[left + i]);
    }

    int i = 0;
    int j = middle;
    int out = left;

    while (i < leftLength && j < right) {
        if (counts.less(a[j], buffer[i])) {
            counts.write(a[out++], a[j++]);
        }
        else {
            counts.write(a[out++], buffer[i++]);
        }
    }
    while (i < leftLength) {
        counts.write(a[out++], buffer[i++]);
    }

    runs[index].length = right - left;
    runs.erase(runs.begin() + index + 1);
}

void collapse(Array& a, Array& buffer, std::vector<Run>& runs, Counts& counts) {
    while (runs.size() > 1) {
        int index = static_cast<int>(runs.size()) - 2;

        if ((index > 0 &&
             runs[index - 1].length <= runs[index].length + runs[index + 1].length) ||
            (index > 1 &&
             runs[index - 2].length <= runs[index - 1].length + runs[index].length)) {

            if (runs[index - 1].length < runs[index + 1].length) {
                --index;
            }
        }
        else if (runs[index].length > runs[index + 1].length) {
            break;
        }

        mergeAt(a, buffer, runs, index, counts);
    }
}

Counts timsort(Array& a) {
    Counts counts;
    Array buffer(a.size());
    std::vector<Run> runs;

    int size = static_cast<int>(a.size());
    int minRun = min_run(size);

    int left = 0;

    while (left < size) {
        int right = scanRun(a, left, size, counts);

        int minEnd = left + std::min(minRun, size - left);
        int end = std::max(right, minEnd);

        insertion(a, left, end, right - 1, counts);

        runs.push_back({left, end - left});

        collapse(a, buffer, runs, counts);

        left = end;
    }

    while (runs.size() > 1) {
        int index = static_cast<int>(runs.size()) - 2;

        if (index > 0 &&
            runs[index - 1].length < runs[index + 1].length) {
            --index;
        }

        mergeAt(a, buffer, runs, index, counts);
    }

    return counts;
}

std::pair<Counts, Counts> check(const Array& input) {
    auto less = [](const Item& x, const Item& y) {
        return x.key < y.key;
    };

    Array expected = input;
    Array a = input;
    Array b = input;

    std::stable_sort(expected.begin(), expected.end(), less);

    Counts ic = introsort(a);
    Counts tc = timsort(b);

    assert(std::is_sorted(a.begin(), a.end(), less));
    assert(std::is_sorted(b.begin(), b.end(), less));

    Array original = input;
    auto byPosition = [](const Item& x, const Item& y) {
        return x.position < y.position;
    };

    std::sort(original.begin(), original.end(), byPosition);

    Array sortedA = a;
    Array sortedB = b;

    std::sort(sortedA.begin(), sortedA.end(), byPosition);
    std::sort(sortedB.begin(), sortedB.end(), byPosition);

    assert(sortedA == original);
    assert(sortedB == original);

    assert(b == expected);

    return {ic, tc};
}

int main() {
    std::ofstream csv("sort_results.csv");

    if (!csv.is_open()) {
        std::cerr << "Failed to open CSV file\n";
        return 1;
    }

    csv << std::fixed << std::setprecision(3);

    csv << "type,n,intro_cmp,tim_cmp,intro_write,tim_write\n";
    for (int n : {0, 1, 2, 15, 16, 17, 31, 32, 63, 64, 65, 257, 4097}) {
        Array a;

        for (int i = 0; i < n; ++i) {
            a.push_back({7, i});
        }

        check(a);

        for (int i = 0; i < n; ++i) {
            a[i].key = (37 * i) % 13;
        }

        check(a);
    }

    Array forcedHeap;

    for (int i = 0; i < 100; ++i) {
        forcedHeap.push_back({(i * 17) % 23, i});
    }

    Counts fallback;
    introSort(forcedHeap, 0, 100, 0, fallback);

    assert(std::is_sorted(
        forcedHeap.begin(),
        forcedHeap.end(),
        [](const Item& x, const Item& y) {
            return x.key < y.key;
        }
    ));

    std::mt19937 rng(2302026);
    constexpr int trials = 100;

    const char* types[] = {
        "random",
        "sorted",
        "reversed",
        "partially_sorted"
    };

    for (int type = 0; type < 4; ++type) {
        for (int n : {100, 1000, 10000, 100000, 1000000}) {
            Counts it, tt;

            for (int trial = 0; trial < trials; ++trial) {
                std::vector<int> keys(n);

                for (int& key : keys) {
                    key = static_cast<int>(rng() >> 1);
                }

                if (type == 1) {
                    std::sort(keys.begin(), keys.end());
                }

                if (type == 2) {
                    std::sort(keys.rbegin(), keys.rend());
                }

                if (type == 3) {
                    for (int l = 0; l < n; l += 128) {
                        std::sort(
                            keys.begin() + l,
                            keys.begin() + std::min(n, l + 128)
                        );
                    }
                }

                Array input;

                for (int i = 0; i < n; ++i) {
                    input.push_back({keys[i], i});
                }

                auto [ic, tc] = check(input);

                it.comparisons += ic.comparisons;
                it.writes += ic.writes;

                tt.comparisons += tc.comparisons;
                tt.writes += tc.writes;
            }

            csv
                << types[type] << ','
                << n << ','
                << double(it.comparisons) / trials << ','
                << double(tt.comparisons) / trials << ','
                << double(it.writes) / trials << ','
                << double(tt.writes) / trials << '\n';
                    }
    }
    csv.close();

    std::cout << "Results saved to sort_results.csv\n";
    return 0;
}
