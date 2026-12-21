#include <algorithm>
#include <cassert>
#include <cstdint>
#include <iostream>
#include <iomanip>
#include <random>
#include <set>
#include <vector>
#include <fstream>
#include <chrono>

struct Item {
    int key;
    int position;

    bool operator==(const Item& other) const {
        return key == other.key && position == other.position;
    }
};
using Array = std::vector<Item>;

bool less(const Item& first, const Item& second) {
    return first.key < second.key;
}

void write(Item& target, const Item& value) {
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

void insertion(Array& a, int left, int right, int first) {
    for (int i = first + 1; i < right; ++i) {
        Item current = a[i];
        int j = i - 1;

        while (j >= left && less(current, a[j])) {
            write(a[j + 1], a[j]);
            --j;
        }

        if (j != i - 1) {
            write(a[j + 1], current);
        }
    }
}

void siftDown(Array& a, int left, int heapSize, int root) {
    while (root * 2 + 1 < heapSize) {
        int child = 2 * root + 1;
        int rightChild = child + 1;

        if (rightChild < heapSize &&
            less(a[left + child], a[left + rightChild])) {
            child = rightChild;
        }

        if (!less(a[left + root], a[left + child])) {
            return;
        }

        exchange(a, left + root, left + child);

        root = child;
    }
}

void heapSort(Array& a, int left, int right){
    int heapSize = right - left;
    for (int i = heapSize / 2; i > 0; --i) {
        siftDown(a, left, heapSize, i - 1);
    }
    for (int size = heapSize - 1; size > 0; --size) {
        exchange(a, left, left + size);

        siftDown(a, left, size, 0);
    }
}

Item medianOfThree(Item first, Item second, Item third) {
    if (less(second, first)) {
        std::swap(first, second);
    }

    if (less(third, second)) {
        std::swap(second, third);
    }

    if (less(second, first)) {
        std::swap(first, second);
    }

    return second;
}

std::pair<int, int> partition(
    Array& a,
    int left,
    int right
) {
    Item pivot = medianOfThree(
        a[left],
        a[left + (right - left) / 2],
        a[right - 1]
    );

    int i = left;
    int j = right - 1;

    while (i <= j) {
        while (i <= j && less(a[i], pivot)) {
            ++i;
        }

        while (i <= j && less(pivot, a[j])) {
            --j;
        }

        if (i <= j) {
            exchange(a, i, j);
            ++i;
            --j;
        }
    }

    return {j + 1, i};
}

void introSort(Array& a, int left, int right, int depth){
    while (right - left > 16) {
        if (depth == 0) {
            heapSort(a, left, right);
            return;
        }
        --depth;

        std::pair<int, int> result =
            partition(a, left, right);

        int leftEnd = result.first;
        int rightBegin = result.second;

        if (leftEnd - left < right - rightBegin) {
            introSort(a, left, leftEnd, depth);
            left = rightBegin;
        }
        else {
            introSort(a, rightBegin, right, depth);
            right = leftEnd;
        }
    }
    insertion(a, left, right, left);
}

void introsort(Array& a) {
    int depth = 0;

    for (int n = static_cast<int>(a.size()); n > 1; n /= 2) {
        depth += 2;
    }

    introSort(
        a,
        0,
        static_cast<int>(a.size()),
        depth
    );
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

int scanRun(Array& a, int left, int size){
    if (left + 1 == size){
        return size;
    };

    int right = left + 2;

    if (less(a[left + 1], a[left])) {
        while (right < size && less(a[right], a[right - 1])) {
            ++right;
        }

        for (int i = left, j = right - 1; i < j; ++i, --j) {
            exchange(a, i, j);
        }
    }    
    else {
        while (right < size && !less(a[right], a[right - 1])) {
            ++right;
        }
    }

    return right;
}

void mergeAt(Array& a, Array& buffer, std::vector<Run>& runs,
             int index) {
    int left = runs[index].start;
    int leftLength = runs[index].length;

    int middle = left + leftLength;
    int right = middle + runs[index + 1].length;

    for (int i = 0; i < leftLength; ++i) {
        write(buffer[i], a[left + i]);
    }

    int i = 0;
    int j = middle;
    int out = left;

    while (i < leftLength && j < right) {
        if (less(a[j], buffer[i])) {
            write(a[out++], a[j++]);
        }
        else {
            write(a[out++], buffer[i++]);
        }
    }
    while (i < leftLength) {
        write(a[out++], buffer[i++]);
    }

    runs[index].length = right - left;
    runs.erase(runs.begin() + index + 1);
}

void collapse(Array& a, Array& buffer, std::vector<Run>& runs) {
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

        mergeAt(a, buffer, runs, index);
    }
}

void timsort(Array& a) {
    Array buffer(a.size());
    std::vector<Run> runs;

    int size = static_cast<int>(a.size());
    int minRun = min_run(size);

    int left = 0;

    while (left < size) {
        int right = scanRun(a, left, size);

        int minEnd = left + std::min(minRun, size - left);
        int end = std::max(right, minEnd);

        insertion(a, left, end, right - 1);

        runs.push_back({left, end - left});

        collapse(a, buffer, runs);

        left = end;
    }

    while (runs.size() > 1) {
        int index = static_cast<int>(runs.size()) - 2;

        if (index > 0 &&
            runs[index - 1].length < runs[index + 1].length) {
            --index;
        }

        mergeAt(a, buffer, runs, index);
    }
}



int main() {
    std::ofstream csv("sort_time_results.csv");

    if (!csv.is_open()) {
        std::cerr << "Failed to open CSV file\n";
        return 1;
    }

    csv << std::fixed << std::setprecision(3);

    csv << "type,n,intro_ms,tim_ms\n";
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
            double introTotal = 0;
            double timTotal = 0;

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

                Array a = input;
                Array b = input;

                auto startIntro = std::chrono::steady_clock::now();
                introsort(a);
                auto endIntro = std::chrono::steady_clock::now();

                auto startTim = std::chrono::steady_clock::now();
                timsort(b);
                auto endTim = std::chrono::steady_clock::now();

                double introTime =
                    std::chrono::duration<double, std::milli>(
                        endIntro - startIntro
                    ).count();

                double timTime =
                    std::chrono::duration<double, std::milli>(
                        endTim - startTim
                    ).count();
                                auto compareKeys = [](const Item& x, const Item& y) {
                    return x.key < y.key;
                };

                assert(std::is_sorted(
                    a.begin(), a.end(), compareKeys
                ));

                assert(std::is_sorted(
                    b.begin(), b.end(), compareKeys
                ));
                
                introTotal += introTime;
                timTotal += timTime;
            }

            csv
                << types[type] << ','
                << n << ','
                << introTotal / trials << ','
                << timTotal / trials << '\n';
                    }
    }
    csv.close();

    std::cout << "Results saved to sort_time_results.csv\n";
    return 0;
}
