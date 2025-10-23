#ifndef DFP_H
#define DFP_H

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>
#include <utility>
#include <optional>

#include <dpu>

#include <mutex>
#include <deque>

#include "param.h"

class DFP_Growth {
public:
    DFP_Growth(const std::string& file_path, int min_support): _file_path(file_path), _min_support(min_support) {
        _file.open(_file_path);
        if (!_file.is_open()) {
            throw std::runtime_error("Could not open file: " + _file_path);
        }
        dpu::DpuSet system = dpu::DpuSet::allocate(NR_DPUS, DPU_CONFIG);
        system.load(DPU_FP_GROWTH);
    }

    ~DFP_Growth() {
        if (_file.is_open()) {
            _file.close();
        }
    }

    void seek_to_start();
    std::vector<std::pair<std::vector<int>, int>> count_frequency(std::vector<std::vector<int>>& frequent_items);
    std::vector<std::vector<int>> fp_growth(std::vector<std::vector<int>>& items);

    std::vector<std::vector<int>> launch_fp_growth();
    std::vector<std::vector<int>> filter_fp_growth(std::vector<std::vector<int>>& items);

private:
    std::unordered_map<int, int> _item_priority = {};
    std::string _file_path;
    std::ifstream _file;
    int _min_support;
    std::vector<int> _item_count;
    // DPU methods removed for CPU build
};

#endif