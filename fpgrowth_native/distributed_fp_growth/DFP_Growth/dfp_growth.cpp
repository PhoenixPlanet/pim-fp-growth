#include "include/dfp_growth.h"
#include "include/param.h"

#include <algorithm>
#include <vector>
#include <cstdint>
#include <thread>
#include <atomic>
#include <mutex>

void DFP_Growth::seek_to_start() {
    _file.clear();
    _file.seekg(0, std::ios::beg);
}

std::streampos find_next_line(std::ifstream& file, std::streampos start) {
    file.seekg(start);
    char ch;
    while(file.get(ch)) {
        if(ch == '\n') {
            return file.tellg(); 
        }
    }
    return file.tellg();
}

std::vector<std::pair<std::streampos, std::streampos>> divide_file(std::ifstream& file, int num_parts) {
    if (num_parts <= 0) {
        return {};
    }

    std::vector<std::pair<std::streampos, std::streampos>> parts;
    file.seekg(0, std::ios::end);
    std::streampos end = file.tellg();
    file.seekg(0, std::ios::beg);

    if (end == 0) {
        return {};
    }

    if (num_parts == 1) {
        parts.emplace_back(0, end);
        return parts;
    }

    std::streampos part_size = end / num_parts;
    std::streampos current_start = 0;

    for (int i = 0; i < num_parts - 1; ++i) {
        std::streampos ideal_split_point = (i + 1) * part_size;
        
        if (ideal_split_point >= end) {
            break; 
        }

        std::streampos next_start = find_next_line(file, ideal_split_point);
        
        if (next_start > current_start && next_start < end) {
            parts.emplace_back(current_start, next_start);
            current_start = next_start;
        } else {
            break;
        }
    }

    if (current_start < end) {
        parts.emplace_back(current_start, end);
    }

    return parts;
}

std::vector<std::vector<int>> DFP_Growth::fp_growth(std::vector<std::vector<int>>& items) {
    // Placeholder for actual FP-Growth implementation
    // This function should build the FP-Tree, mine frequent itemsets, and return them
    return {};
}

// Count frequency of itemsets
std::vector<std::pair<std::vector<int>, int>> DFP_Growth::count_frequency(std::vector<std::vector<int>>& frequent_items) {
    seek_to_start();

    int num_threads = std::thread::hardware_concurrency();
    if (num_threads == 0) num_threads = 4;

    std::vector<std::pair<std::vector<int>, std::atomic<int>>> item_frequencies;
    for (const auto& itemset : frequent_items) {
        item_frequencies.emplace_back(itemset, 0);
    }

    std::vector<std::vector<std::vector<int>>> all_results(num_threads);
    std::vector<std::pair<std::streampos, std::streampos>> parts = divide_file(_file, num_threads);
    std::vector<std::thread> threads;

    for (int i = 0; i < num_threads; i++) {
        threads.emplace_back([this, i, &parts, &all_results, &item_frequencies]() {
            std::ifstream thread_file(_file_path); // Open a separate file stream for each thread
            thread_file.seekg(parts[i].first);
            std::string line;
            while (thread_file.tellg() < parts[i].second && std::getline(thread_file, line)) {
                std::istringstream iss(line);
                std::vector<int> items;
                int item;
                while (iss >> item) {
                    if (_item_count[item] >= _min_support) {
                        items.push_back(item);
                    }
                }
                if (!items.empty()) {
                    for (auto& pair : item_frequencies) {
                        if (std::includes(items.begin(), items.end(), pair.first.begin(), pair.first.end())) {
                            // Atomic increment
                            pair.second.fetch_add(1, std::memory_order_relaxed);
                        }
                    }
                }
            }
        });
    }
    for (auto& t : threads) t.join();

    // Convert atomic<int> back to regular int for return
    std::vector<std::pair<std::vector<int>, int>> result;
    for (const auto& pair : item_frequencies) {
        result.emplace_back(pair.first, pair.second.load());
    }
    return result;
}

std::vector<std::vector<int>> DFP_Growth::launch_fp_growth() {
    _item_count.resize(NR_DB_ITEMS, 0);
    
    seek_to_start();
    // CPU version: use std::thread for parallel histogram counting
    int num_threads = std::thread::hardware_concurrency();
    if (num_threads == 0) num_threads = 4;

    std::vector<std::vector<std::vector<int>>> all_results(num_threads);
    std::vector<std::pair<std::streampos, std::streampos>> parts = divide_file(_file, num_threads);
    std::vector<std::thread> threads;

    for (int i = 0; i < num_threads; i++) {
        threads.emplace_back([this, i, &parts, &all_results]() {
            std::ifstream thread_file(_file_path); // Open a separate file stream for each thread
            thread_file.seekg(parts[i].first);
            std::string line;
            std::vector<std::vector<int>> transaction_items;
            while (thread_file.tellg() < parts[i].second && std::getline(thread_file, line)) {
                //if(thread_file.eof()) break; // Check for end of file
                std::istringstream iss(line);
                std::vector<int> items;
                int item;
                while (iss >> item) {
                    if (_item_count[item] >= _min_support) {
                        items.push_back(item);
                    }
                }
                if (!items.empty()) {
                    transaction_items.push_back(items);
                }
            }
            all_results[i] = fp_growth(transaction_items);
        });
    }
    for (auto& t : threads) t.join();
    // Combine results from all threads
    std::vector<std::vector<int>> results;
    for (const auto& result : all_results) {
        results.insert(results.end(), result.begin(), result.end());
    }

    #ifdef PRINT
    for (auto& items : results) {
        printf("Filtered items: ");
        for (int item : items) {
            printf("%d ", item);
        }
        printf("\n");
    }
    #endif
    return results;
}

std::vector<std::vector<int>> DFP_Growth::filter_fp_growth(std::vector<std::vector<int>>& items) {
    std::vector<std::pair<std::vector<int>, int>> frequent_items = count_frequency(items);
    std::vector<std::vector<int>> filtered_items;
    for (const auto& item_pair : frequent_items) {
        if (item_pair.second >= _min_support) {
            filtered_items.push_back(item_pair.first);
        }
    }
    return filtered_items;
}